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
  YYSYMBOL_112_concrete_TypeDeclaration_ = 112, /* "concrete TypeDeclaration"  */
  YYSYMBOL_113_ = 113,                     /* '{'  */
  YYSYMBOL_114_ = 114,                     /* '}'  */
  YYSYMBOL_115_ = 115,                     /* '('  */
  YYSYMBOL_116_ = 116,                     /* ')'  */
  YYSYMBOL_117_ = 117,                     /* ';'  */
  YYSYMBOL_118_ = 118,                     /* ','  */
  YYSYMBOL_119_ = 119,                     /* ':'  */
  YYSYMBOL_120_ = 120,                     /* '['  */
  YYSYMBOL_121_ = 121,                     /* ']'  */
  YYSYMBOL_122_ = 122,                     /* '!'  */
  YYSYMBOL_123_ = 123,                     /* '.'  */
  YYSYMBOL_124_ = 124,                     /* '<'  */
  YYSYMBOL_125_ = 125,                     /* '@'  */
  YYSYMBOL_YYACCEPT = 126,                 /* $accept  */
  YYSYMBOL_ParsedGrammar = 127,            /* ParsedGrammar  */
  YYSYMBOL_ModuleList = 128,               /* ModuleList  */
  YYSYMBOL_ModuleDefinition = 129,         /* ModuleDefinition  */
  YYSYMBOL_130_1 = 130,                    /* $@1  */
  YYSYMBOL_optObjectIdentifier = 131,      /* optObjectIdentifier  */
  YYSYMBOL_ObjectIdentifier = 132,         /* ObjectIdentifier  */
  YYSYMBOL_ObjectIdentifierBody = 133,     /* ObjectIdentifierBody  */
  YYSYMBOL_ObjectIdentifierElement = 134,  /* ObjectIdentifierElement  */
  YYSYMBOL_optModuleDefinitionFlags = 135, /* optModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlags = 136,    /* ModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlag = 137,     /* ModuleDefinitionFlag  */
  YYSYMBOL_optModuleBody = 138,            /* optModuleBody  */
  YYSYMBOL_ModuleBody = 139,               /* ModuleBody  */
  YYSYMBOL_AssignmentList = 140,           /* AssignmentList  */
  YYSYMBOL_Assignment = 141,               /* Assignment  */
  YYSYMBOL_142_2 = 142,                    /* $@2  */
  YYSYMBOL_optImports = 143,               /* optImports  */
  YYSYMBOL_ImportsDefinition = 144,        /* ImportsDefinition  */
  YYSYMBOL_optImportsBundleSet = 145,      /* optImportsBundleSet  */
  YYSYMBOL_ImportsBundleSet = 146,         /* ImportsBundleSet  */
  YYSYMBOL_AssignedIdentifier = 147,       /* AssignedIdentifier  */
  YYSYMBOL_ImportsBundle = 148,            /* ImportsBundle  */
  YYSYMBOL_ImportsList = 149,              /* ImportsList  */
  YYSYMBOL_ImportsElement = 150,           /* ImportsElement  */
  YYSYMBOL_optExports = 151,               /* optExports  */
  YYSYMBOL_ExportsDefinition = 152,        /* ExportsDefinition  */
  YYSYMBOL_ExportsBody = 153,              /* ExportsBody  */
  YYSYMBOL_ExportsElement = 154,           /* ExportsElement  */
  YYSYMBOL_ValueSet = 155,                 /* ValueSet  */
  YYSYMBOL_ValueSetTypeAssignment = 156,   /* ValueSetTypeAssignment  */
  YYSYMBOL_DefinedType = 157,              /* DefinedType  */
  YYSYMBOL_DataTypeReference = 158,        /* DataTypeReference  */
  YYSYMBOL_ParameterArgumentList = 159,    /* ParameterArgumentList  */
  YYSYMBOL_ParameterArgumentName = 160,    /* ParameterArgumentName  */
  YYSYMBOL_ActualParameterList = 161,      /* ActualParameterList  */
  YYSYMBOL_ActualParameter = 162,          /* ActualParameter  */
  YYSYMBOL_optComponentTypeLists = 163,    /* optComponentTypeLists  */
  YYSYMBOL_ComponentTypeLists = 164,       /* ComponentTypeLists  */
  YYSYMBOL_ComponentType = 165,            /* ComponentType  */
  YYSYMBOL_AlternativeTypeLists = 166,     /* AlternativeTypeLists  */
  YYSYMBOL_AlternativeType = 167,          /* AlternativeType  */
  YYSYMBOL_ObjectClass = 168,              /* ObjectClass  */
  YYSYMBOL_optUNIQUE = 169,                /* optUNIQUE  */
  YYSYMBOL_FieldSpec = 170,                /* FieldSpec  */
  YYSYMBOL_ClassField = 171,               /* ClassField  */
  YYSYMBOL_optWithSyntax = 172,            /* optWithSyntax  */
  YYSYMBOL_WithSyntax = 173,               /* WithSyntax  */
  YYSYMBOL_174_3 = 174,                    /* $@3  */
  YYSYMBOL_WithSyntaxList = 175,           /* WithSyntaxList  */
  YYSYMBOL_WithSyntaxToken = 176,          /* WithSyntaxToken  */
  YYSYMBOL_ExtensionAndException = 177,    /* ExtensionAndException  */
  YYSYMBOL_Type = 178,                     /* Type  */
  YYSYMBOL_TaggedType = 179,               /* TaggedType  */
  YYSYMBOL_DefinedUntaggedType = 180,      /* DefinedUntaggedType  */
  YYSYMBOL_UntaggedType = 181,             /* UntaggedType  */
  YYSYMBOL_MaybeIndirectTaggedType = 182,  /* MaybeIndirectTaggedType  */
  YYSYMBOL_NSTD_IndirectMarker = 183,      /* NSTD_IndirectMarker  */
  YYSYMBOL_MaybeIndirectTypeDeclaration = 184, /* MaybeIndirectTypeDeclaration  */
  YYSYMBOL_TypeDeclaration = 185,          /* TypeDeclaration  */
  YYSYMBOL_ConcreteTypeDeclaration = 186,  /* ConcreteTypeDeclaration  */
  YYSYMBOL_ComplexTypeReference = 187,     /* ComplexTypeReference  */
  YYSYMBOL_ComplexTypeReferenceAmpList = 188, /* ComplexTypeReferenceAmpList  */
  YYSYMBOL_ComplexTypeReferenceElement = 189, /* ComplexTypeReferenceElement  */
  YYSYMBOL_PrimitiveFieldReference = 190,  /* PrimitiveFieldReference  */
  YYSYMBOL_FieldName = 191,                /* FieldName  */
  YYSYMBOL_DefinedObjectClass = 192,       /* DefinedObjectClass  */
  YYSYMBOL_ValueAssignment = 193,          /* ValueAssignment  */
  YYSYMBOL_Value = 194,                    /* Value  */
  YYSYMBOL_195_4 = 195,                    /* $@4  */
  YYSYMBOL_SimpleValue = 196,              /* SimpleValue  */
  YYSYMBOL_DefinedValue = 197,             /* DefinedValue  */
  YYSYMBOL_RestrictedCharacterStringValue = 198, /* RestrictedCharacterStringValue  */
  YYSYMBOL_Opaque = 199,                   /* Opaque  */
  YYSYMBOL_OpaqueFirstToken = 200,         /* OpaqueFirstToken  */
  YYSYMBOL_BasicTypeId = 201,              /* BasicTypeId  */
  YYSYMBOL_BasicTypeId_UniverationCompatible = 202, /* BasicTypeId_UniverationCompatible  */
  YYSYMBOL_BuiltinType = 203,              /* BuiltinType  */
  YYSYMBOL_BasicString = 204,              /* BasicString  */
  YYSYMBOL_UnionMark = 205,                /* UnionMark  */
  YYSYMBOL_IntersectionMark = 206,         /* IntersectionMark  */
  YYSYMBOL_optConstraint = 207,            /* optConstraint  */
  YYSYMBOL_optManyConstraints = 208,       /* optManyConstraints  */
  YYSYMBOL_optSizeOrConstraint = 209,      /* optSizeOrConstraint  */
  YYSYMBOL_Constraint = 210,               /* Constraint  */
  YYSYMBOL_ManyConstraints = 211,          /* ManyConstraints  */
  YYSYMBOL_ConstraintSpec = 212,           /* ConstraintSpec  */
  YYSYMBOL_SubtypeConstraint = 213,        /* SubtypeConstraint  */
  YYSYMBOL_ElementSetSpecs = 214,          /* ElementSetSpecs  */
  YYSYMBOL_ElementSetSpec = 215,           /* ElementSetSpec  */
  YYSYMBOL_Unions = 216,                   /* Unions  */
  YYSYMBOL_Intersections = 217,            /* Intersections  */
  YYSYMBOL_IntersectionElements = 218,     /* IntersectionElements  */
  YYSYMBOL_Elements = 219,                 /* Elements  */
  YYSYMBOL_SubtypeElements = 220,          /* SubtypeElements  */
  YYSYMBOL_PermittedAlphabet = 221,        /* PermittedAlphabet  */
  YYSYMBOL_SizeConstraint = 222,           /* SizeConstraint  */
  YYSYMBOL_PatternConstraint = 223,        /* PatternConstraint  */
  YYSYMBOL_ValueRange = 224,               /* ValueRange  */
  YYSYMBOL_LowerEndValue = 225,            /* LowerEndValue  */
  YYSYMBOL_UpperEndValue = 226,            /* UpperEndValue  */
  YYSYMBOL_SingleValue = 227,              /* SingleValue  */
  YYSYMBOL_BitStringValue = 228,           /* BitStringValue  */
  YYSYMBOL_ContainedSubtype = 229,         /* ContainedSubtype  */
  YYSYMBOL_InnerTypeConstraints = 230,     /* InnerTypeConstraints  */
  YYSYMBOL_SingleTypeConstraint = 231,     /* SingleTypeConstraint  */
  YYSYMBOL_MultipleTypeConstraints = 232,  /* MultipleTypeConstraints  */
  YYSYMBOL_FullSpecification = 233,        /* FullSpecification  */
  YYSYMBOL_PartialSpecification = 234,     /* PartialSpecification  */
  YYSYMBOL_TypeConstraints = 235,          /* TypeConstraints  */
  YYSYMBOL_NamedConstraint = 236,          /* NamedConstraint  */
  YYSYMBOL_optPresenceConstraint = 237,    /* optPresenceConstraint  */
  YYSYMBOL_PresenceConstraint = 238,       /* PresenceConstraint  */
  YYSYMBOL_GeneralConstraint = 239,        /* GeneralConstraint  */
  YYSYMBOL_UserDefinedConstraint = 240,    /* UserDefinedConstraint  */
  YYSYMBOL_241_5 = 241,                    /* $@5  */
  YYSYMBOL_ContentsConstraint = 242,       /* ContentsConstraint  */
  YYSYMBOL_ConstraintRangeSpec = 243,      /* ConstraintRangeSpec  */
  YYSYMBOL_TableConstraint = 244,          /* TableConstraint  */
  YYSYMBOL_SimpleTableConstraint = 245,    /* SimpleTableConstraint  */
  YYSYMBOL_ComponentRelationConstraint = 246, /* ComponentRelationConstraint  */
  YYSYMBOL_AtNotationList = 247,           /* AtNotationList  */
  YYSYMBOL_AtNotationElement = 248,        /* AtNotationElement  */
  YYSYMBOL_ComponentIdList = 249,          /* ComponentIdList  */
  YYSYMBOL_optMarker = 250,                /* optMarker  */
  YYSYMBOL_Marker = 251,                   /* Marker  */
  YYSYMBOL_IdentifierList = 252,           /* IdentifierList  */
  YYSYMBOL_IdentifierElement = 253,        /* IdentifierElement  */
  YYSYMBOL_NamedNumberList = 254,          /* NamedNumberList  */
  YYSYMBOL_NamedNumber = 255,              /* NamedNumber  */
  YYSYMBOL_NamedBitList = 256,             /* NamedBitList  */
  YYSYMBOL_NamedBit = 257,                 /* NamedBit  */
  YYSYMBOL_Enumerations = 258,             /* Enumerations  */
  YYSYMBOL_UniverationList = 259,          /* UniverationList  */
  YYSYMBOL_UniverationElement = 260,       /* UniverationElement  */
  YYSYMBOL_SignedNumber = 261,             /* SignedNumber  */
  YYSYMBOL_RealValue = 262,                /* RealValue  */
  YYSYMBOL_optTag = 263,                   /* optTag  */
  YYSYMBOL_Tag = 264,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 265,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 266,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 267,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 268,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 269,            /* optIdentifier  */
  YYSYMBOL_Identifier = 270,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 271,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 272         /* IdentifierAsValue  */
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
#define YYLAST   929

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  126
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  147
/* YYNRULES -- Number of rules.  */
#define YYNRULES  345
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  527

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   365


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   122,     2,     2,     2,     2,     2,     2,
     115,   116,     2,     2,   118,     2,   123,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   119,   117,
     124,     2,     2,     2,   125,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   120,     2,   121,   106,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   113,   108,   114,     2,     2,     2,     2,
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
     105,   107,   109,   110,   111,   112
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   440,   440,   443,   449,   454,   471,   471,   500,   501,
     505,   508,   514,   520,   529,   533,   537,   547,   548,   557,
     560,   569,   572,   575,   578,   582,   603,   604,   613,   626,
     629,   646,   653,   667,   675,   674,   688,   701,   702,   705,
     715,   721,   722,   725,   730,   737,   738,   742,   753,   758,
     765,   771,   777,   787,   788,   800,   803,   806,   814,   819,
     826,   832,   838,   847,   850,   870,   880,   900,   906,   922,
     928,   936,   945,   956,   960,   968,   976,   984,   995,  1000,
    1007,  1008,  1016,  1024,  1047,  1048,  1051,  1056,  1060,  1070,
    1077,  1083,  1090,  1096,  1101,  1108,  1113,  1116,  1123,  1133,
    1134,  1138,  1145,  1155,  1164,  1174,  1186,  1197,  1207,  1218,
    1228,  1239,  1251,  1252,  1259,  1258,  1267,  1271,  1278,  1282,
    1285,  1289,  1295,  1303,  1312,  1323,  1326,  1333,  1355,  1377,
    1400,  1407,  1426,  1427,  1430,  1431,  1437,  1443,  1449,  1459,
    1469,  1475,  1487,  1502,  1510,  1518,  1529,  1540,  1562,  1570,
    1579,  1583,  1588,  1597,  1602,  1607,  1615,  1638,  1648,  1649,
    1650,  1658,  1658,  1666,  1671,  1676,  1681,  1682,  1683,  1684,
    1688,  1689,  1707,  1711,  1716,  1724,  1733,  1748,  1749,  1755,
    1756,  1757,  1758,  1759,  1760,  1761,  1762,  1763,  1764,  1765,
    1766,  1767,  1774,  1775,  1776,  1780,  1786,  1791,  1796,  1801,
    1806,  1815,  1816,  1820,  1824,  1825,  1826,  1827,  1828,  1832,
    1833,  1834,  1835,  1839,  1840,  1847,  1847,  1848,  1848,  1852,
    1853,  1857,  1858,  1862,  1863,  1864,  1868,  1874,  1875,  1884,
    1884,  1886,  1889,  1893,  1894,  1900,  1911,  1912,  1918,  1919,
    1925,  1926,  1933,  1934,  1940,  1941,  1952,  1958,  1964,  1965,
    1967,  1968,  1969,  1974,  1979,  1984,  1989,  2001,  2010,  2011,
    2017,  2018,  2023,  2026,  2031,  2039,  2045,  2057,  2060,  2066,
    2067,  2067,  2068,  2070,  2083,  2088,  2094,  2108,  2109,  2113,
    2116,  2119,  2127,  2128,  2129,  2134,  2133,  2145,  2154,  2155,
    2156,  2157,  2160,  2163,  2172,  2188,  2194,  2200,  2214,  2225,
    2241,  2244,  2264,  2268,  2272,  2276,  2283,  2288,  2294,  2303,
    2308,  2315,  2323,  2333,  2338,  2345,  2353,  2363,  2378,  2383,
    2390,  2397,  2405,  2413,  2420,  2431,  2435,  2442,  2473,  2474,
    2478,  2485,  2491,  2492,  2493,  2494,  2498,  2499,  2500,  2504,
    2508,  2516,  2517,  2523,  2530,  2537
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
  "'|'", "TOK_UNION", "\"..\"", "\"...\"", "\"concrete TypeDeclaration\"",
  "'{'", "'}'", "'('", "')'", "';'", "','", "':'", "'['", "']'", "'!'",
  "'.'", "'<'", "'@'", "$accept", "ParsedGrammar", "ModuleList",
  "ModuleDefinition", "$@1", "optObjectIdentifier", "ObjectIdentifier",
  "ObjectIdentifierBody", "ObjectIdentifierElement",
  "optModuleDefinitionFlags", "ModuleDefinitionFlags",
  "ModuleDefinitionFlag", "optModuleBody", "ModuleBody", "AssignmentList",
  "Assignment", "$@2", "optImports", "ImportsDefinition",
  "optImportsBundleSet", "ImportsBundleSet", "AssignedIdentifier",
  "ImportsBundle", "ImportsList", "ImportsElement", "optExports",
  "ExportsDefinition", "ExportsBody", "ExportsElement", "ValueSet",
  "ValueSetTypeAssignment", "DefinedType", "DataTypeReference",
  "ParameterArgumentList", "ParameterArgumentName", "ActualParameterList",
  "ActualParameter", "optComponentTypeLists", "ComponentTypeLists",
  "ComponentType", "AlternativeTypeLists", "AlternativeType",
  "ObjectClass", "optUNIQUE", "FieldSpec", "ClassField", "optWithSyntax",
  "WithSyntax", "$@3", "WithSyntaxList", "WithSyntaxToken",
  "ExtensionAndException", "Type", "TaggedType", "DefinedUntaggedType",
  "UntaggedType", "MaybeIndirectTaggedType", "NSTD_IndirectMarker",
  "MaybeIndirectTypeDeclaration", "TypeDeclaration",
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
  "UniverationElement", "SignedNumber", "RealValue", "optTag", "Tag",
  "TagTypeValue", "TagClass", "TagPlicit", "TypeRefName", "optIdentifier",
  "Identifier", "IdentifierAsReference", "IdentifierAsValue", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-343)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-259)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
      67,  -343,  -343,    89,   114,    89,  -343,  -343,    89,  -343,
    -343,   -14,    13,   124,  -343,  -343,  -343,  -343,    25,  -343,
      60,   210,  -343,  -343,   146,   115,    94,   101,   141,   118,
     215,   210,  -343,   110,  -343,  -343,  -343,  -343,  -343,   229,
    -343,  -343,   227,    65,   213,  -343,   237,  -343,   158,  -343,
     116,  -343,   202,  -343,  -343,   151,   673,  -343,  -343,  -343,
     204,   176,  -343,   187,   204,  -343,    43,  -343,   212,  -343,
    -343,   288,  -343,  -343,  -343,  -343,  -343,  -343,  -343,  -343,
    -343,  -343,  -343,  -343,  -343,   673,  -343,  -343,  -343,  -343,
    -343,    18,   208,  -343,  -343,  -343,  -343,    89,   204,   226,
    -343,  -343,     6,   827,    32,   338,  -343,   750,  -343,    49,
     340,   -14,  -343,  -343,  -343,   231,  -343,  -343,   256,  -343,
     257,   268,  -343,  -343,  -343,  -343,  -343,   289,   260,  -343,
    -343,  -343,    63,  -343,   232,  -343,  -343,   236,  -343,  -343,
    -343,   344,   244,   238,   240,   246,   319,   275,   254,   258,
     294,   261,   -10,   131,  -343,  -343,   272,  -343,   262,  -343,
    -343,  -343,  -343,  -343,   520,  -343,  -343,   113,  -343,  -343,
    -343,  -343,  -343,   370,   827,   204,   204,   269,   368,  -343,
      89,   302,    11,   356,   279,     8,    56,   222,   380,   272,
      39,   239,   320,  -343,  -343,    39,   321,  -343,  -343,   272,
     614,  -343,  -343,  -343,  -343,  -343,  -343,  -343,  -343,  -343,
    -343,  -343,  -343,  -343,  -343,  -343,  -343,  -343,  -343,  -343,
     271,   276,  -343,  -343,   166,    10,    85,  -343,     6,  -343,
    -343,  -343,  -343,  -343,  -343,   238,   240,   293,   272,   208,
    -343,   216,   228,  -343,   486,   272,  -343,  -343,   285,   295,
     189,   223,  -343,   307,  -343,  -343,  -343,  -343,  -343,   -23,
      77,  -343,  -343,  -343,  -343,  -343,   291,  -343,  -343,  -343,
    -343,    98,  -343,  -343,   380,   380,   296,   127,  -343,  -343,
    -343,  -343,   208,  -343,   301,   298,  -343,  -343,   304,  -343,
     154,  -343,   305,  -343,   341,   309,   306,  -343,  -343,    31,
     208,   393,   208,    89,   311,  -343,  -343,  -343,  -343,  -343,
    -343,   317,  -343,   380,   322,   380,  -343,   310,  -343,   155,
    -343,  -343,  -343,  -343,  -343,   278,   380,   520,  -343,  -343,
     208,  -343,    31,    -3,    31,   336,    -3,    31,   330,   113,
    -343,  -343,   506,  -343,  -343,  -343,  -343,   272,   325,   324,
    -343,  -343,   323,  -343,  -343,   506,  -343,  -343,   506,   506,
     326,   331,   392,   312,  -343,   380,  -343,   177,  -343,   328,
     270,  -343,     8,   750,   272,  -343,  -343,    56,   270,  -343,
     380,   270,   208,  -343,    23,   520,  -343,  -343,  -343,    31,
     334,  -343,   335,  -343,   327,   208,  -343,  -343,   208,  -343,
     614,  -343,   428,  -343,  -343,  -343,  -343,  -343,  -343,   315,
    -343,  -343,  -343,    31,  -343,  -343,   354,  -343,  -343,  -343,
    -343,  -343,  -343,    46,  -343,  -343,  -343,  -343,   333,   223,
    -343,  -343,  -343,   329,  -343,  -343,  -343,  -343,  -343,  -343,
     380,    99,  -343,  -343,  -343,  -343,  -343,  -343,   339,   342,
    -343,   343,   345,  -343,    24,  -343,  -343,  -343,  -343,  -343,
      22,   182,  -343,  -343,  -343,  -343,  -343,  -343,  -343,  -343,
     351,   347,   191,  -343,   272,   486,  -343,  -343,   350,   352,
    -343,  -343,  -343,  -343,     3,   278,   380,   346,  -343,  -343,
     327,  -343,  -343,  -343,   380,  -343,   380,    79,  -343,  -343,
    -343,  -343,  -343,   428,   346,   380,  -343,    45,   193,  -343,
    -343,  -343,  -343,  -343,  -343,  -343,  -343,  -343,    45,    35,
    -343,  -343,  -343,    26,  -343,  -343,  -343
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   339,   340,     0,     0,     3,     4,     6,     2,     1,
       5,     8,     0,     0,     9,   343,    16,    11,     0,    12,
      14,    17,    10,    13,     0,     0,     0,     0,     0,     0,
       0,    18,    19,     0,    25,    23,    21,    24,    22,     0,
      20,    15,    53,     0,     0,    27,    37,    54,     0,    57,
       0,    58,    60,    62,     7,    41,     0,    38,    56,    55,
       0,     0,    40,     0,    42,    43,     0,    48,    50,    52,
     201,     0,   202,   203,   204,   205,   206,   214,   207,   208,
     209,   210,   211,   212,   213,    28,    29,    33,    31,    32,
      36,   328,   328,    59,    61,    39,    44,     0,     0,     0,
      34,    30,   328,     0,   332,     0,   125,     0,   329,   336,
       0,    45,    49,    51,    35,     0,    68,    67,     0,   179,
       0,     0,   193,   185,   189,   192,   180,     0,     0,   181,
     184,   188,     0,    71,     0,   191,   190,    73,   334,   335,
     333,     0,     0,   143,   144,     0,   140,     0,     0,   193,
       0,   192,   223,   223,   133,   126,   221,   132,    65,   195,
     134,   338,   337,   330,     0,    46,    47,     0,   194,   187,
     186,   183,   182,     0,     0,     0,     0,     0,     0,    64,
       0,     0,     0,     0,   194,   328,     0,     0,     0,     0,
     328,     0,     0,   224,   225,   328,     0,   128,   227,   222,
       0,   263,   172,   264,   325,   326,   327,   173,   174,   164,
     163,   165,   161,   157,   158,   159,   168,   169,   166,   167,
       0,   344,   345,   170,   328,   328,     0,   101,   328,    72,
      77,    76,    75,    74,   331,   143,   144,     0,     0,   328,
     259,     0,     0,   232,     0,   221,   266,   262,     0,   233,
     236,   238,   240,   242,   244,   248,   249,   251,   252,     0,
     246,   247,   250,   145,   151,   152,   147,   148,   150,   146,
     200,     0,   306,   308,     0,     0,   122,     0,    93,    96,
      97,   130,   328,   324,     0,   317,   318,   323,   320,   142,
       0,   309,     0,   254,     0,     0,    85,    86,    92,   302,
     328,     0,   328,   161,     0,   229,   231,   230,   282,   284,
     283,   292,   293,   341,     0,   341,   228,   163,    83,     0,
      78,    80,    81,    82,   344,     0,     0,     0,   156,   153,
     328,   104,   302,   302,   302,    99,   302,   302,   112,     0,
      70,    69,     0,   253,   265,   255,   256,     0,     0,     0,
     127,    63,     0,   215,   216,     0,   217,   218,     0,     0,
     288,     0,     0,     0,   199,     0,   141,     0,   313,     0,
       0,   135,   328,     0,   221,    95,   197,     0,     0,   196,
       0,     0,   328,   136,   328,     0,   304,    90,   303,   302,
       0,   287,     0,   226,     0,   328,   342,   137,   328,    66,
       0,   177,   162,   175,   178,   171,   160,   105,   110,     0,
     109,   111,   100,   302,   107,   108,     0,    98,   113,   102,
     237,   269,   267,     0,   268,   270,   271,   245,   234,   239,
     241,   243,   289,   290,   261,   257,   260,   149,   307,   198,
       0,     0,   123,   124,    94,   131,   129,   319,     0,     0,
     310,     0,     0,    91,   328,    87,   305,    89,   285,   294,
       0,     0,   296,   130,   130,    79,   176,   154,   155,   106,
       0,     0,     0,   274,   219,     0,   291,   314,     0,     0,
     322,   321,   312,   311,     0,     0,     0,   298,   300,   295,
       0,   138,   139,   114,     0,   272,     0,   277,   220,   235,
     315,   316,    88,   286,   299,     0,   297,     0,     0,   275,
     280,   281,   279,   276,   278,   301,   118,   119,     0,     0,
     116,   120,   273,     0,   115,   117,   121
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -343,  -343,   451,   318,  -343,  -343,   359,  -343,   439,  -343,
    -343,   436,  -343,  -343,  -343,   387,  -343,  -343,  -343,  -343,
    -343,  -343,   411,  -343,   378,  -343,  -343,  -343,   417,   348,
    -343,  -106,  -343,  -343,   313,  -343,    78,   290,    34,    96,
    -343,   117,   263,  -343,  -343,   153,  -343,  -343,  -343,   -11,
    -207,  -174,   -88,  -343,  -343,   399,  -159,  -343,  -127,   135,
    -343,   355,  -343,   147,  -171,   284,   287,  -343,  -148,  -343,
    -191,  -170,  -343,    28,  -343,   -50,  -343,  -343,     4,  -343,
    -343,  -343,  -232,   372,  -150,  -343,  -343,  -343,   353,  -239,
    -343,   171,   169,  -279,  -343,  -343,   186,  -343,  -343,  -343,
    -343,   179,  -343,  -343,  -343,  -343,  -343,  -343,  -343,    51,
      47,  -343,  -343,  -343,  -343,  -343,  -343,  -343,  -343,  -343,
    -343,  -343,    57,    62,  -241,  -343,  -343,   181,  -343,   170,
    -343,   111,  -343,  -343,   175,  -146,  -343,  -178,  -343,  -343,
    -343,  -343,    15,   241,   -12,  -343,  -342
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    13,    14,    18,    19,    30,
      31,    32,    44,    45,    85,    86,   114,    56,    57,    63,
      64,   166,    65,    66,    67,    46,    47,    50,    51,   318,
      87,   245,    88,   132,   133,   319,   320,   295,   296,   297,
     277,   278,   116,   413,   226,   227,   417,   418,   507,   519,
     520,   298,   105,   106,   246,   321,   299,   373,   374,   156,
     157,   158,   266,   267,   521,   333,   334,    89,   247,   325,
     214,   215,   216,   402,   403,   159,   135,   160,   136,   355,
     358,   497,   197,   192,   198,   199,   304,   305,   248,   249,
     250,   251,   252,   253,   254,   255,   256,   257,   258,   259,
     435,   260,   217,   261,   262,   422,   424,   425,   426,   472,
     473,   513,   514,   307,   308,   485,   309,   362,   310,   311,
     312,   461,   462,   487,   387,   388,   271,   272,   290,   291,
     367,   368,   284,   285,   286,   218,   219,   107,   108,   109,
     141,   163,   220,   395,   221,   222,   223
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   154,   193,   193,   110,   349,    20,   281,   502,   322,
     268,   279,   281,   350,   117,     7,   213,   281,     7,    15,
       7,   102,    15,     7,    15,    16,   280,   454,   328,   329,
     323,    53,   516,    15,    15,    15,    15,    16,   385,   293,
     287,   516,   115,    69,    92,   264,   265,   517,    53,   316,
      15,   516,    69,   134,   264,   265,   517,    15,    52,   138,
      90,   294,   294,   420,   264,   265,   517,    15,   204,   205,
      68,    91,   385,    92,   386,    52,    15,   294,   189,    68,
     431,   474,     1,     2,     1,     2,    69,   360,   343,    90,
      48,   408,   410,   411,   154,   414,   415,    97,   161,    12,
      91,   361,   510,   190,   281,   191,     1,     2,   386,   162,
      15,   478,   111,    68,     9,   139,     1,     2,   137,   276,
     409,   384,   281,   375,   134,   270,   104,    17,   104,   140,
     104,   103,   224,   225,   276,   276,   332,   335,   104,    22,
     341,   389,   446,   104,   104,   486,   518,   526,   457,   524,
     276,   344,   474,   -84,   474,   518,   511,   471,    33,   104,
     512,    98,    15,   231,   233,   518,    21,   283,     1,     2,
     273,     3,   469,   282,   288,    24,   292,   173,   300,   406,
      34,   174,    49,   300,   328,   329,    35,  -258,   324,   137,
     230,   232,   268,    36,   281,   263,   269,   421,   279,   338,
     442,  -258,    37,   339,   281,    62,   281,   330,   448,   322,
      38,   451,   364,   280,   391,    15,   365,   463,    39,   189,
     464,     1,     2,   453,   443,   345,    41,    15,    25,   346,
     323,   287,   449,    59,    60,   452,   499,   456,    26,   143,
     144,   371,   407,   331,   195,   372,   191,   201,   202,   203,
      15,   204,   205,   206,   207,   208,   235,   236,    42,    27,
      54,    28,   366,   369,   237,   347,   348,   154,   379,   399,
      29,   479,   380,   400,   -26,    58,   281,    43,   301,   302,
    -103,    15,   204,   205,  -103,   401,   104,     1,     2,    15,
      94,   439,   209,   238,   154,   440,   489,   353,   354,    55,
     490,   396,   239,   396,    95,   495,   100,   522,   240,   496,
     210,   496,   525,   404,   405,    61,   525,   241,   392,     1,
       2,   264,   265,    10,   498,    99,    10,   189,   104,   356,
     357,   264,   265,   211,   467,   468,   491,   492,   194,   194,
     113,   142,   242,   164,   167,   168,   169,   170,   171,   172,
     243,   175,   303,   273,   244,   176,   177,   178,   324,   182,
     282,   180,   183,   181,   184,   288,   324,   185,   292,   324,
     187,   186,   300,   228,   188,   200,   201,   202,   203,    15,
     204,   205,   206,   207,   208,   235,   236,   191,   324,   274,
     234,    15,   275,   237,   326,   327,   313,   315,   342,   351,
     201,   202,   203,    15,   204,   205,   206,   207,   208,     1,
       2,   324,   359,   352,   363,   376,   377,   382,   370,   378,
     381,   209,   238,   383,   384,  -180,   390,   393,   369,   324,
     394,   239,   412,   416,   428,   466,   397,   240,   423,   210,
     427,   433,   300,   441,   470,   209,   241,   458,   488,   459,
     432,   475,   460,   476,     8,   480,   189,    23,   481,   482,
     434,   483,   211,   210,   493,   494,   500,    40,   501,   505,
     165,   242,   101,   404,   488,    96,   112,    93,   465,   243,
     455,   212,   324,   244,   324,   314,   211,   229,   484,   444,
     179,   340,   419,   515,   201,   202,   203,    15,   204,   205,
     206,   207,   208,   235,   236,   212,   155,   523,   445,   336,
     437,   237,   337,   503,   201,   202,   203,    15,   204,   205,
     206,   207,   208,   235,   236,   196,   429,   430,   201,   202,
     203,    15,   204,   205,   206,   207,   208,     1,     2,   209,
     238,   436,   289,   509,   306,   508,   438,   506,   504,   239,
     450,   477,   447,     0,     0,   240,   398,   210,     0,   209,
     238,     0,     0,     0,   241,     0,     0,     0,     0,   239,
       0,     0,     0,   209,   189,   240,     0,   210,     0,     0,
     211,     0,     0,     0,   241,     0,     0,     0,     0,   242,
       0,   210,     0,     0,   189,     0,     0,     0,     0,   212,
     211,   244,     0,     0,     0,     0,     0,     0,     0,   242,
       0,     0,     0,     0,   211,     0,     0,     0,     0,   212,
       0,   244,   201,   202,   203,    15,   204,   205,   206,   207,
     208,   235,   236,   212,     0,     0,   145,     0,     0,     0,
     146,     0,     0,     0,   147,    70,   119,     0,   120,   148,
       0,     0,     0,     0,     0,     0,     0,     0,   121,     0,
       0,     0,   149,     0,     0,     0,   123,   209,     0,   124,
      72,    73,    74,     0,     0,     0,     0,     0,   150,     0,
     151,    75,     0,     0,    15,   317,    76,   127,    77,   128,
       1,     2,     0,     0,     0,     0,    78,     0,   129,   130,
     152,   153,     0,     0,    70,    79,     0,    80,   211,     0,
       0,     0,    81,   131,    82,    83,    84,     0,     0,    71,
       0,     0,     0,     0,     0,     0,     0,   178,     0,    72,
      73,    74,     0,     0,     0,     0,     0,     0,     0,     0,
      75,     0,     0,     0,     0,    76,     0,    77,     0,     0,
       0,     0,     0,     0,     0,    78,     0,     0,     0,     0,
       0,     0,     0,     0,    79,     0,    80,   143,   144,     0,
       0,    81,   145,    82,    83,    84,   146,     0,     0,     0,
     147,    70,   119,     0,   120,   148,     0,     0,     0,     0,
       0,     0,     0,     0,   121,     0,     0,     0,   149,     0,
       0,     0,   123,     0,     0,   124,    72,    73,    74,     0,
       0,     0,     0,     0,   150,     0,   151,    75,     0,     0,
       0,   126,    76,   127,    77,   128,     0,     0,     0,     0,
       0,     0,    78,     0,   129,   130,   152,   153,     0,     0,
       0,    79,     0,    80,     1,     2,     0,     0,    81,   131,
      82,    83,    84,     0,     0,     0,     0,   118,    70,   119,
       0,   120,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   121,     0,     0,     0,   122,     0,     0,     0,   123,
       0,     0,   124,    72,    73,    74,     0,     0,     0,     0,
       0,     0,     0,   125,    75,     0,     0,     0,   126,    76,
     127,    77,   128,     0,     0,     0,     0,     0,     0,    78,
       0,   129,   130,     0,     0,     0,     0,     0,    79,     0,
      80,     0,     0,     0,     0,    81,   131,    82,    83,    84
};

static const yytype_int16 yycheck[] =
{
      12,   107,   152,   153,    92,   244,    18,   185,     5,   200,
     181,   185,   190,   245,   102,     0,   164,   195,     3,    11,
       5,     3,    11,     8,    11,    12,   185,     4,    18,    19,
     200,    43,     6,    11,    11,    11,    11,    12,    41,   189,
     186,     6,    36,    55,    56,    19,    20,    21,    60,   199,
      11,     6,    64,   103,    19,    20,    21,    11,    43,    27,
      56,    38,    38,   342,    19,    20,    21,    11,    12,    13,
      55,    56,    41,    85,    77,    60,    11,    38,    88,    64,
     359,   423,    17,    18,    17,    18,    98,   110,   238,    85,
      25,   332,   333,   334,   200,   336,   337,    54,    49,   113,
      85,   124,    23,   113,   282,   115,    17,    18,    77,    60,
      11,    12,    97,    98,     0,    83,    17,    18,   103,   111,
     123,   118,   300,   282,   174,   114,   120,   114,   120,    97,
     120,   113,    19,    20,   111,   111,   224,   225,   120,   114,
     228,   300,   374,   120,   120,   123,   120,   121,   389,   114,
     111,   239,   494,   114,   496,   120,    77,   111,    12,   120,
      81,   118,    11,   175,   176,   120,    42,   111,    17,    18,
     182,   104,   413,   185,   186,   115,   188,   114,   190,   327,
      65,   118,   117,   195,    18,    19,    92,   110,   200,   174,
     175,   176,   363,    92,   372,   180,   181,   347,   372,   114,
     370,   124,    61,   118,   382,    54,   384,    41,   378,   400,
      92,   381,   114,   372,   302,    11,   118,   395,     3,    88,
     398,    17,    18,   382,   370,     9,   116,    11,    18,   241,
     400,   377,   378,   117,   118,   381,   475,   385,    28,    17,
      18,   114,   330,    77,   113,   118,   115,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    29,    49,
      47,    51,   274,   275,    25,    37,    38,   373,   114,   114,
      60,   441,   118,   118,    47,   117,   454,    50,    39,    40,
     114,    11,    12,    13,   118,     7,   120,    17,    18,    11,
     114,   114,    53,    54,   400,   118,   114,   108,   109,    62,
     118,   313,    63,   315,   117,   114,    18,   114,    69,   118,
      71,   118,   519,   325,   326,   113,   523,    78,   303,    17,
      18,    19,    20,     5,   474,   113,     8,    88,   120,   106,
     107,    19,    20,    94,    19,    20,   463,   464,   152,   153,
     114,     3,   103,     3,   113,    89,    89,    79,    59,    89,
     111,   119,   113,   365,   115,   119,    12,   113,   370,   113,
     372,   123,    43,   123,    89,   377,   378,   113,   380,   381,
      76,   113,   384,     3,   113,   113,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,   115,   400,    33,
     121,    11,   113,    25,   123,   119,    76,    76,   105,   114,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,   423,   105,   118,   123,   114,   118,    76,   122,   115,
     115,    53,    54,   114,   118,   115,    33,   116,   440,   441,
     113,    63,    96,   103,   111,     7,   114,    69,   113,    71,
     116,   110,   454,   115,    90,    53,    78,   113,   460,   114,
     124,   118,   125,   124,     3,   116,    88,    18,   116,   116,
      68,   116,    94,    71,   113,   118,   116,    31,   116,   123,
     111,   103,    85,   485,   486,    64,    98,    60,   400,   111,
     384,   113,   494,   115,   496,   195,    94,   174,   454,   372,
     142,   228,   339,   505,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,   113,   107,   518,   373,   225,
     363,    25,   225,   485,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,   153,   355,   358,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    53,
      54,   362,   187,   496,   191,   494,   365,   490,   486,    63,
     380,   440,   377,    -1,    -1,    69,   315,    71,    -1,    53,
      54,    -1,    -1,    -1,    78,    -1,    -1,    -1,    -1,    63,
      -1,    -1,    -1,    53,    88,    69,    -1,    71,    -1,    -1,
      94,    -1,    -1,    -1,    78,    -1,    -1,    -1,    -1,   103,
      -1,    71,    -1,    -1,    88,    -1,    -1,    -1,    -1,   113,
      94,   115,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   103,
      -1,    -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,   113,
      -1,   115,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,   113,    -1,    -1,    22,    -1,    -1,    -1,
      26,    -1,    -1,    -1,    30,    31,    32,    -1,    34,    35,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    44,    -1,
      -1,    -1,    48,    -1,    -1,    -1,    52,    53,    -1,    55,
      56,    57,    58,    -1,    -1,    -1,    -1,    -1,    64,    -1,
      66,    67,    -1,    -1,    11,    71,    72,    73,    74,    75,
      17,    18,    -1,    -1,    -1,    -1,    82,    -1,    84,    85,
      86,    87,    -1,    -1,    31,    91,    -1,    93,    94,    -1,
      -1,    -1,    98,    99,   100,   101,   102,    -1,    -1,    46,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   113,    -1,    56,
      57,    58,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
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
      -1,    91,    -1,    93,    17,    18,    -1,    -1,    98,    99,
     100,   101,   102,    -1,    -1,    -1,    -1,    30,    31,    32,
      -1,    34,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    44,    -1,    -1,    -1,    48,    -1,    -1,    -1,    52,
      -1,    -1,    55,    56,    57,    58,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    66,    67,    -1,    -1,    -1,    71,    72,
      73,    74,    75,    -1,    -1,    -1,    -1,    -1,    -1,    82,
      -1,    84,    85,    -1,    -1,    -1,    -1,    -1,    91,    -1,
      93,    -1,    -1,    -1,    -1,    98,    99,   100,   101,   102
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    17,    18,   104,   127,   128,   129,   268,   128,     0,
     129,   130,   113,   131,   132,    11,    12,   114,   133,   134,
     270,    42,   114,   134,   115,    18,    28,    49,    51,    60,
     135,   136,   137,    12,    65,    92,    92,    61,    92,     3,
     137,   116,    29,    50,   138,   139,   151,   152,    25,   117,
     153,   154,   268,   270,    47,    62,   143,   144,   117,   117,
     118,   113,    54,   145,   146,   148,   149,   150,   268,   270,
      31,    46,    56,    57,    58,    67,    72,    74,    82,    91,
      93,    98,   100,   101,   102,   140,   141,   156,   158,   193,
     204,   268,   270,   154,   114,   117,   148,    54,   118,   113,
      18,   141,     3,   113,   120,   178,   179,   263,   264,   265,
     178,   268,   150,   114,   142,    36,   168,   178,    30,    32,
      34,    44,    48,    52,    55,    66,    71,    73,    75,    84,
      85,    99,   159,   160,   201,   202,   204,   268,    27,    83,
      97,   266,     3,    17,    18,    22,    26,    30,    35,    48,
      64,    66,    86,    87,   157,   181,   185,   186,   187,   201,
     203,    49,    60,   267,     3,   132,   147,   113,    89,    89,
      79,    59,    89,   114,   118,   119,   119,    12,   113,   155,
     123,   123,   113,    43,    89,   113,   113,    76,   113,    88,
     113,   115,   209,   210,   222,   113,   209,   208,   210,   211,
     113,     8,     9,    10,    12,    13,    14,    15,    16,    53,
      71,    94,   113,   194,   196,   197,   198,   228,   261,   262,
     268,   270,   271,   272,    19,    20,   170,   171,     3,   160,
     268,   270,   268,   270,   121,    17,    18,    25,    54,    63,
      69,    78,   103,   111,   115,   157,   180,   194,   214,   215,
     216,   217,   218,   219,   220,   221,   222,   223,   224,   225,
     227,   229,   230,   268,    19,    20,   188,   189,   190,   268,
     114,   252,   253,   270,    33,   113,   111,   166,   167,   177,
     182,   263,   270,   111,   258,   259,   260,   261,   270,   187,
     254,   255,   270,   210,    38,   163,   164,   165,   177,   182,
     270,    39,    40,   113,   212,   213,   214,   239,   240,   242,
     244,   245,   246,    76,   163,    76,   210,    71,   155,   161,
     162,   181,   196,   197,   270,   195,   123,   119,    18,    19,
      41,    77,   178,   191,   192,   178,   191,   192,   114,   118,
     168,   178,   105,   210,   178,     9,   270,    37,    38,   215,
     208,   114,   118,   108,   109,   205,   106,   107,   206,   105,
     110,   124,   243,   123,   114,   118,   270,   256,   257,   270,
     122,   114,   118,   183,   184,   182,   114,   118,   115,   114,
     118,   115,    76,   114,   118,    41,    77,   250,   251,   182,
      33,   178,   268,   116,   113,   269,   270,   114,   269,   114,
     118,     7,   199,   200,   270,   270,   194,   178,   250,   123,
     250,   250,    96,   169,   250,   250,   103,   172,   173,   171,
     219,   210,   231,   113,   232,   233,   234,   116,   111,   217,
     218,   219,   124,   110,    68,   226,   227,   189,   253,   114,
     118,   115,   197,   261,   167,   185,   208,   260,   197,   261,
     255,   197,   261,   182,     4,   165,   194,   250,   113,   114,
     125,   247,   248,   263,   263,   162,     7,    19,    20,   250,
      90,   111,   235,   236,   272,   118,   124,   257,    12,   197,
     116,   116,   116,   116,   164,   241,   123,   249,   270,   114,
     118,   184,   184,   113,   118,   114,   118,   207,   210,   215,
     116,   116,     5,   199,   249,   123,   248,   174,   235,   236,
      23,    77,    81,   237,   238,   270,     6,    21,   120,   175,
     176,   190,   114,   175,   114,   176,   121
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   126,   127,   127,   128,   128,   130,   129,   131,   131,
     132,   132,   133,   133,   134,   134,   134,   135,   135,   136,
     136,   137,   137,   137,   137,   137,   138,   138,   139,   140,
     140,   141,   141,   141,   142,   141,   141,   143,   143,   144,
     144,   145,   145,   146,   146,   147,   147,   148,   149,   149,
     150,   150,   150,   151,   151,   152,   152,   152,   153,   153,
     154,   154,   154,   155,   156,   157,   157,   158,   158,   158,
     158,   159,   159,   160,   160,   160,   160,   160,   161,   161,
     162,   162,   162,   162,   163,   163,   164,   164,   164,   165,
     165,   165,   165,   166,   166,   167,   167,   167,   168,   169,
     169,   170,   170,   171,   171,   171,   171,   171,   171,   171,
     171,   171,   172,   172,   174,   173,   175,   175,   176,   176,
     176,   176,   177,   177,   177,   178,   179,   180,   181,   182,
     183,   184,   185,   185,   186,   186,   186,   186,   186,   186,
     186,   186,   186,   187,   187,   187,   187,   187,   188,   188,
     189,   190,   190,   191,   191,   191,   192,   193,   194,   194,
     194,   195,   194,   196,   196,   196,   196,   196,   196,   196,
     197,   197,   198,   198,   198,   199,   199,   200,   200,   201,
     201,   201,   201,   201,   201,   201,   201,   201,   201,   201,
     201,   201,   202,   202,   202,   203,   203,   203,   203,   203,
     203,   204,   204,   204,   204,   204,   204,   204,   204,   204,
     204,   204,   204,   204,   204,   205,   205,   206,   206,   207,
     207,   208,   208,   209,   209,   209,   210,   211,   211,   212,
     212,   213,   214,   214,   214,   214,   215,   215,   216,   216,
     217,   217,   218,   218,   219,   219,   220,   220,   220,   220,
     220,   220,   220,   221,   222,   223,   223,   224,   225,   225,
     226,   226,   227,   228,   228,   229,   229,   230,   230,   231,
     232,   232,   233,   234,   235,   235,   236,   237,   237,   238,
     238,   238,   239,   239,   239,   241,   240,   242,   243,   243,
     243,   243,   244,   244,   245,   246,   247,   247,   248,   248,
     249,   249,   250,   250,   251,   251,   252,   252,   253,   254,
     254,   255,   255,   256,   256,   257,   257,   258,   259,   259,
     260,   260,   260,   260,   260,   261,   261,   262,   263,   263,
     264,   265,   266,   266,   266,   266,   267,   267,   267,   268,
     268,   269,   269,   270,   271,   272
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     2,     1,     1,     2,     0,     9,     0,     1,
       3,     2,     1,     2,     1,     4,     1,     0,     1,     1,
       2,     2,     2,     2,     2,     2,     0,     1,     3,     1,
       2,     1,     1,     1,     0,     3,     1,     0,     1,     3,
       2,     0,     1,     1,     2,     0,     1,     4,     1,     3,
       1,     3,     1,     0,     1,     3,     3,     2,     1,     3,
       1,     3,     1,     3,     4,     1,     4,     3,     3,     6,
       6,     1,     3,     1,     3,     3,     3,     3,     1,     3,
       1,     1,     1,     1,     0,     1,     1,     3,     5,     3,
       2,     3,     1,     1,     3,     2,     1,     1,     5,     0,
       1,     1,     3,     1,     2,     3,     4,     3,     3,     3,
       3,     3,     0,     1,     0,     6,     1,     2,     1,     1,
       1,     3,     1,     3,     3,     1,     2,     2,     2,     3,
       0,     2,     1,     1,     1,     4,     4,     4,     6,     6,
       1,     4,     3,     1,     1,     3,     3,     3,     1,     3,
       1,     1,     1,     1,     3,     3,     1,     4,     1,     1,
       3,     0,     3,     1,     1,     1,     1,     1,     1,     1,
       1,     3,     1,     1,     1,     1,     2,     1,     1,     1,
       1,     1,     2,     2,     1,     1,     2,     2,     1,     1,
       1,     1,     1,     1,     2,     1,     4,     4,     5,     4,
       3,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     0,
       1,     0,     1,     0,     1,     1,     3,     1,     2,     1,
       1,     1,     1,     1,     3,     5,     1,     3,     1,     3,
       1,     3,     1,     3,     1,     3,     1,     1,     1,     1,
       1,     1,     1,     2,     2,     2,     2,     3,     1,     1,
       1,     1,     1,     1,     1,     2,     1,     3,     3,     1,
       1,     1,     3,     5,     1,     3,     3,     0,     1,     1,
       1,     1,     1,     1,     1,     0,     5,     2,     1,     2,
       2,     3,     1,     1,     3,     4,     1,     3,     2,     3,
       1,     3,     0,     1,     1,     2,     1,     3,     1,     1,
       3,     4,     4,     1,     3,     4,     4,     1,     1,     3,
       1,     4,     4,     1,     1,     1,     1,     1,     0,     1,
       2,     4,     0,     1,     1,     1,     0,     1,     1,     1,
       1,     0,     1,     1,     1,     1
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
  YY_USE (yykind);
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
#line 440 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2011 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 443 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2019 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 449 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2029 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 454 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2038 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 471 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2044 "asn1p_y.c"
    break;

  case 7: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN optModuleBody TOK_END  */
#line 476 "asn1p_y.y"
                        {

		(yyval.a_module) = currentModule;

		if((yyvsp[-1].a_module)) {
			asn1p_module_t tmp = *((yyval.a_module));
			*((yyval.a_module)) = *((yyvsp[-1].a_module));
			*((yyvsp[-1].a_module)) = tmp;
			asn1p_module_free((yyvsp[-1].a_module));
		} else {
			/* There's a chance that a module is just plain empty */
		}

		(yyval.a_module)->ModuleName = (yyvsp[-8].tv_str);
		(yyval.a_module)->module_oid = (yyvsp[-6].a_oid);
		(yyval.a_module)->module_flags = (yyvsp[-4].a_module_flags);
	}
#line 2066 "asn1p_y.c"
    break;

  case 8: /* optObjectIdentifier: %empty  */
#line 500 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2072 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: ObjectIdentifier  */
#line 501 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2078 "asn1p_y.c"
    break;

  case 10: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 505 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2086 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' '}'  */
#line 508 "asn1p_y.y"
                  {
		(yyval.a_oid) = 0;
	}
#line 2094 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 514 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2105 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 520 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2116 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierElement: Identifier  */
#line 529 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2125 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 533 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2134 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: "number"  */
#line 537 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2143 "asn1p_y.c"
    break;

  case 17: /* optModuleDefinitionFlags: %empty  */
#line 547 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2149 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 548 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2157 "asn1p_y.c"
    break;

  case 19: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 557 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2165 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 560 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2173 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 569 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2181 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 572 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2189 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 575 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2197 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 578 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2205 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 582 "asn1p_y.y"
                                                {
		/* X.680Amd1 specifies TAG and XER */
		if(strcmp((yyvsp[-1].tv_str), "TAG") == 0) {
		 	(yyval.a_module_flags) = MSF_TAG_INSTRUCTIONS;
		} else if(strcmp((yyvsp[-1].tv_str), "XER") == 0) {
		 	(yyval.a_module_flags) = MSF_XER_INSTRUCTIONS;
		} else {
			fprintf(stderr,
				"WARNING: %s INSTRUCTIONS at %s:%d: "
				"Unrecognized encoding reference\n",
				(yyvsp[-1].tv_str), ASN_FILENAME, yylineno);
		 	(yyval.a_module_flags) = MSF_unk_INSTRUCTIONS;
		}
		free((yyvsp[-1].tv_str));
	}
#line 2225 "asn1p_y.c"
    break;

  case 26: /* optModuleBody: %empty  */
#line 603 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2231 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: ModuleBody  */
#line 604 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2239 "asn1p_y.c"
    break;

  case 28: /* ModuleBody: optExports optImports AssignmentList  */
#line 613 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2254 "asn1p_y.c"
    break;

  case 29: /* AssignmentList: Assignment  */
#line 626 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2262 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: AssignmentList Assignment  */
#line 629 "asn1p_y.y"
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
#line 2277 "asn1p_y.c"
    break;

  case 31: /* Assignment: DataTypeReference  */
#line 646 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2289 "asn1p_y.c"
    break;

  case 32: /* Assignment: ValueAssignment  */
#line 653 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2301 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueSetTypeAssignment  */
#line 667 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2313 "asn1p_y.c"
    break;

  case 34: /* $@2: %empty  */
#line 675 "asn1p_y.y"
                { asn1p_lexer_hack_push_encoding_control(); }
#line 2319 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference $@2  */
#line 676 "asn1p_y.y"
                        {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[-1].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[-1].tv_str));
		(yyval.a_module) = 0;
	}
#line 2332 "asn1p_y.c"
    break;

  case 36: /* Assignment: BasicString  */
#line 688 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2342 "asn1p_y.c"
    break;

  case 37: /* optImports: %empty  */
#line 701 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2348 "asn1p_y.c"
    break;

  case 39: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 705 "asn1p_y.y"
                                            {
		if(!saved_aid && 0)
			return asn1p_report("Unterminated IMPORTS FROM, "
					"expected semicolon ';'");
		saved_aid = 0;
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2360 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 715 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2368 "asn1p_y.c"
    break;

  case 41: /* optImportsBundleSet: %empty  */
#line 721 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2374 "asn1p_y.c"
    break;

  case 43: /* ImportsBundleSet: ImportsBundle  */
#line 725 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2384 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 730 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2393 "asn1p_y.c"
    break;

  case 45: /* AssignedIdentifier: %empty  */
#line 737 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2399 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: ObjectIdentifier  */
#line 738 "asn1p_y.y"
                           { (yyval.a_aid).oid = (yyvsp[0].a_oid); }
#line 2405 "asn1p_y.c"
    break;

  case 47: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier  */
#line 742 "asn1p_y.y"
                                                            {
		(yyval.a_xports) = (yyvsp[-3].a_xports);
		(yyval.a_xports)->fromModuleName = (yyvsp[-1].tv_str);
		(yyval.a_xports)->identifier = (yyvsp[0].a_aid);
		/* This stupid thing is used for look-back hack. */
		saved_aid = (yyval.a_xports)->identifier.oid ? 0 : &((yyval.a_xports)->identifier);
		checkmem((yyval.a_xports));
	}
#line 2418 "asn1p_y.c"
    break;

  case 48: /* ImportsList: ImportsElement  */
#line 753 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2428 "asn1p_y.c"
    break;

  case 49: /* ImportsList: ImportsList ',' ImportsElement  */
#line 758 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2437 "asn1p_y.c"
    break;

  case 50: /* ImportsElement: TypeRefName  */
#line 765 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2448 "asn1p_y.c"
    break;

  case 51: /* ImportsElement: TypeRefName '{' '}'  */
#line 771 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2459 "asn1p_y.c"
    break;

  case 52: /* ImportsElement: Identifier  */
#line 777 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2470 "asn1p_y.c"
    break;

  case 53: /* optExports: %empty  */
#line 787 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2476 "asn1p_y.c"
    break;

  case 54: /* optExports: ExportsDefinition  */
#line 788 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 2490 "asn1p_y.c"
    break;

  case 55: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 800 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 2498 "asn1p_y.c"
    break;

  case 56: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 803 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 2506 "asn1p_y.c"
    break;

  case 57: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 806 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 2516 "asn1p_y.c"
    break;

  case 58: /* ExportsBody: ExportsElement  */
#line 814 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2526 "asn1p_y.c"
    break;

  case 59: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 819 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2535 "asn1p_y.c"
    break;

  case 60: /* ExportsElement: TypeRefName  */
#line 826 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2546 "asn1p_y.c"
    break;

  case 61: /* ExportsElement: TypeRefName '{' '}'  */
#line 832 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2557 "asn1p_y.c"
    break;

  case 62: /* ExportsElement: Identifier  */
#line 838 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2568 "asn1p_y.c"
    break;

  case 63: /* ValueSet: '{' ElementSetSpecs '}'  */
#line 847 "asn1p_y.y"
                                  { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 2574 "asn1p_y.c"
    break;

  case 64: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 850 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 2586 "asn1p_y.c"
    break;

  case 65: /* DefinedType: ComplexTypeReference  */
#line 870 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2598 "asn1p_y.c"
    break;

  case 66: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 880 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2611 "asn1p_y.c"
    break;

  case 67: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 900 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
	}
#line 2622 "asn1p_y.c"
    break;

  case 68: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 906 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 2633 "asn1p_y.c"
    break;

  case 69: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 922 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
	}
#line 2643 "asn1p_y.c"
    break;

  case 70: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 928 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
	}
#line 2653 "asn1p_y.c"
    break;

  case 71: /* ParameterArgumentList: ParameterArgumentName  */
#line 936 "asn1p_y.y"
                              {
		int ret;
		(yyval.a_plist) = asn1p_paramlist_new(yylineno);
		checkmem((yyval.a_plist));
		ret = asn1p_paramlist_add_param((yyval.a_plist), (yyvsp[0].a_parg).governor, (yyvsp[0].a_parg).argument);
		checkmem(ret == 0);
		asn1p_ref_free((yyvsp[0].a_parg).governor);
		free((yyvsp[0].a_parg).argument);
	}
#line 2667 "asn1p_y.c"
    break;

  case 72: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 945 "asn1p_y.y"
                                                          {
		int ret;
		(yyval.a_plist) = (yyvsp[-2].a_plist);
		ret = asn1p_paramlist_add_param((yyval.a_plist), (yyvsp[0].a_parg).governor, (yyvsp[0].a_parg).argument);
		checkmem(ret == 0);
		asn1p_ref_free((yyvsp[0].a_parg).governor);
		free((yyvsp[0].a_parg).argument);
	}
#line 2680 "asn1p_y.c"
    break;

  case 73: /* ParameterArgumentName: TypeRefName  */
#line 956 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2689 "asn1p_y.c"
    break;

  case 74: /* ParameterArgumentName: TypeRefName ':' Identifier  */
#line 960 "asn1p_y.y"
                                     {
		int ret;
		(yyval.a_parg).governor = asn1p_ref_new(yylineno, currentModule);
		ret = asn1p_ref_add_component((yyval.a_parg).governor, (yyvsp[-2].tv_str), 0);
		checkmem(ret == 0);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
		free((yyvsp[-2].tv_str));
	}
#line 2702 "asn1p_y.c"
    break;

  case 75: /* ParameterArgumentName: TypeRefName ':' TypeRefName  */
#line 968 "asn1p_y.y"
                                      {
		int ret;
		(yyval.a_parg).governor = asn1p_ref_new(yylineno, currentModule);
		ret = asn1p_ref_add_component((yyval.a_parg).governor, (yyvsp[-2].tv_str), 0);
		checkmem(ret == 0);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
		free((yyvsp[-2].tv_str));
	}
#line 2715 "asn1p_y.c"
    break;

  case 76: /* ParameterArgumentName: BasicTypeId ':' Identifier  */
#line 976 "asn1p_y.y"
                                     {
		int ret;
		(yyval.a_parg).governor = asn1p_ref_new(yylineno, currentModule);
		ret = asn1p_ref_add_component((yyval.a_parg).governor,
			ASN_EXPR_TYPE2STR((yyvsp[-2].a_type)), 1);
		checkmem(ret == 0);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2728 "asn1p_y.c"
    break;

  case 77: /* ParameterArgumentName: BasicTypeId ':' TypeRefName  */
#line 984 "asn1p_y.y"
                                      {
		int ret;
		(yyval.a_parg).governor = asn1p_ref_new(yylineno, currentModule);
		ret = asn1p_ref_add_component((yyval.a_parg).governor,
			ASN_EXPR_TYPE2STR((yyvsp[-2].a_type)), 1);
		checkmem(ret == 0);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2741 "asn1p_y.c"
    break;

  case 78: /* ActualParameterList: ActualParameter  */
#line 995 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2751 "asn1p_y.c"
    break;

  case 79: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1000 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2760 "asn1p_y.c"
    break;

  case 81: /* ActualParameter: SimpleValue  */
#line 1008 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 2773 "asn1p_y.c"
    break;

  case 82: /* ActualParameter: DefinedValue  */
#line 1016 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 2786 "asn1p_y.c"
    break;

  case 83: /* ActualParameter: ValueSet  */
#line 1024 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->expr_type = A1TC_VALUESET;
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 2797 "asn1p_y.c"
    break;

  case 84: /* optComponentTypeLists: %empty  */
#line 1047 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 2803 "asn1p_y.c"
    break;

  case 85: /* optComponentTypeLists: ComponentTypeLists  */
#line 1048 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 2809 "asn1p_y.c"
    break;

  case 86: /* ComponentTypeLists: ComponentType  */
#line 1051 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2819 "asn1p_y.c"
    break;

  case 87: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1056 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2828 "asn1p_y.c"
    break;

  case 88: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft ComponentTypeLists TOK_VBracketRight  */
#line 1060 "asn1p_y.y"
                                                                                       {
		(yyval.a_expr) = (yyvsp[-4].a_expr);
		(yyvsp[-1].a_expr)->meta_type = AMT_TYPE;
		(yyvsp[-1].a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyvsp[-1].a_expr)->marker.flags |= EM_OPTIONAL;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
	}
#line 2840 "asn1p_y.c"
    break;

  case 89: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1070 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 2852 "asn1p_y.c"
    break;

  case 90: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1077 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 2863 "asn1p_y.c"
    break;

  case 91: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1083 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2875 "asn1p_y.c"
    break;

  case 92: /* ComponentType: ExtensionAndException  */
#line 1090 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 2883 "asn1p_y.c"
    break;

  case 93: /* AlternativeTypeLists: AlternativeType  */
#line 1096 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2893 "asn1p_y.c"
    break;

  case 94: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1101 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2902 "asn1p_y.c"
    break;

  case 95: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1108 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
	}
#line 2912 "asn1p_y.c"
    break;

  case 96: /* AlternativeType: ExtensionAndException  */
#line 1113 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 2920 "asn1p_y.c"
    break;

  case 97: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1116 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 2929 "asn1p_y.c"
    break;

  case 98: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1123 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 2941 "asn1p_y.c"
    break;

  case 99: /* optUNIQUE: %empty  */
#line 1133 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 2947 "asn1p_y.c"
    break;

  case 100: /* optUNIQUE: TOK_UNIQUE  */
#line 1134 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 2953 "asn1p_y.c"
    break;

  case 101: /* FieldSpec: ClassField  */
#line 1138 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2965 "asn1p_y.c"
    break;

  case 102: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1145 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2974 "asn1p_y.c"
    break;

  case 103: /* ClassField: TOK_typefieldreference  */
#line 1155 "asn1p_y.y"
                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_NOMARK;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 2988 "asn1p_y.c"
    break;

  case 104: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1164 "asn1p_y.y"
                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3002 "asn1p_y.c"
    break;

  case 105: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1174 "asn1p_y.y"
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
#line 3017 "asn1p_y.c"
    break;

  case 106: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1186 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), (yyvsp[-2].a_expr));
	}
#line 3031 "asn1p_y.c"
    break;

  case 107: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1197 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3044 "asn1p_y.c"
    break;

  case 108: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1207 "asn1p_y.y"
                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3058 "asn1p_y.c"
    break;

  case 109: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1218 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3071 "asn1p_y.c"
    break;

  case 110: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1228 "asn1p_y.y"
                                                {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3085 "asn1p_y.c"
    break;

  case 111: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1239 "asn1p_y.y"
                                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OSFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3099 "asn1p_y.c"
    break;

  case 112: /* optWithSyntax: %empty  */
#line 1251 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 3105 "asn1p_y.c"
    break;

  case 113: /* optWithSyntax: WithSyntax  */
#line 1252 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 3113 "asn1p_y.c"
    break;

  case 114: /* $@3: %empty  */
#line 1259 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 3119 "asn1p_y.c"
    break;

  case 115: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@3 WithSyntaxList '}'  */
#line 1261 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 3127 "asn1p_y.c"
    break;

  case 116: /* WithSyntaxList: WithSyntaxToken  */
#line 1267 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3136 "asn1p_y.c"
    break;

  case 117: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1271 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3145 "asn1p_y.c"
    break;

  case 118: /* WithSyntaxToken: TOK_whitespace  */
#line 1278 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 3154 "asn1p_y.c"
    break;

  case 119: /* WithSyntaxToken: TOK_Literal  */
#line 1282 "asn1p_y.y"
                      {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 3162 "asn1p_y.c"
    break;

  case 120: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1285 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 3171 "asn1p_y.c"
    break;

  case 121: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1289 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 3179 "asn1p_y.c"
    break;

  case 122: /* ExtensionAndException: "..."  */
#line 1295 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3192 "asn1p_y.c"
    break;

  case 123: /* ExtensionAndException: "..." '!' DefinedValue  */
#line 1303 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3206 "asn1p_y.c"
    break;

  case 124: /* ExtensionAndException: "..." '!' SignedNumber  */
#line 1312 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3220 "asn1p_y.c"
    break;

  case 126: /* TaggedType: optTag UntaggedType  */
#line 1326 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_tag);
    }
#line 3229 "asn1p_y.c"
    break;

  case 127: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1333 "asn1p_y.y"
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
#line 3253 "asn1p_y.c"
    break;

  case 128: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1355 "asn1p_y.y"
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
#line 3277 "asn1p_y.c"
    break;

  case 129: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1377 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-2].a_tag);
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
#line 3302 "asn1p_y.c"
    break;

  case 130: /* NSTD_IndirectMarker: %empty  */
#line 1400 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 3311 "asn1p_y.c"
    break;

  case 131: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1407 "asn1p_y.y"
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
#line 3332 "asn1p_y.c"
    break;

  case 135: /* ConcreteTypeDeclaration: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1431 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3343 "asn1p_y.c"
    break;

  case 136: /* ConcreteTypeDeclaration: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 1437 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3354 "asn1p_y.c"
    break;

  case 137: /* ConcreteTypeDeclaration: TOK_SET '{' optComponentTypeLists '}'  */
#line 1443 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3365 "asn1p_y.c"
    break;

  case 138: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1449 "asn1p_y.y"
                                                                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-4].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_tag);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3380 "asn1p_y.c"
    break;

  case 139: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1459 "asn1p_y.y"
                                                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-4].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_tag);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3395 "asn1p_y.c"
    break;

  case 140: /* ConcreteTypeDeclaration: TOK_ANY  */
#line 1469 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3406 "asn1p_y.c"
    break;

  case 141: /* ConcreteTypeDeclaration: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 1475 "asn1p_y.y"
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
#line 3423 "asn1p_y.c"
    break;

  case 142: /* ConcreteTypeDeclaration: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 1487 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3435 "asn1p_y.c"
    break;

  case 143: /* ComplexTypeReference: TOK_typereference  */
#line 1502 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 3448 "asn1p_y.c"
    break;

  case 144: /* ComplexTypeReference: TOK_capitalreference  */
#line 1510 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 3461 "asn1p_y.c"
    break;

  case 145: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 1518 "asn1p_y.y"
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
#line 3477 "asn1p_y.c"
    break;

  case 146: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 1529 "asn1p_y.y"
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
#line 3493 "asn1p_y.c"
    break;

  case 147: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1540 "asn1p_y.y"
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
#line 3517 "asn1p_y.c"
    break;

  case 148: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 1562 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 3530 "asn1p_y.c"
    break;

  case 149: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 1570 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 3542 "asn1p_y.c"
    break;

  case 151: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 1583 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 3551 "asn1p_y.c"
    break;

  case 152: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 1588 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 3560 "asn1p_y.c"
    break;

  case 153: /* FieldName: TOK_typefieldreference  */
#line 1597 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 3570 "asn1p_y.c"
    break;

  case 154: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 1602 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 3580 "asn1p_y.c"
    break;

  case 155: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 1607 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 3590 "asn1p_y.c"
    break;

  case 156: /* DefinedObjectClass: TOK_capitalreference  */
#line 1615 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 3600 "asn1p_y.c"
    break;

  case 157: /* ValueAssignment: Identifier Type TOK_PPEQ Value  */
#line 1638 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3612 "asn1p_y.c"
    break;

  case 160: /* Value: Identifier ':' Value  */
#line 1650 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 3625 "asn1p_y.c"
    break;

  case 161: /* $@4: %empty  */
#line 1658 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3631 "asn1p_y.c"
    break;

  case 162: /* Value: '{' $@4 Opaque  */
#line 1658 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
	}
#line 3641 "asn1p_y.c"
    break;

  case 163: /* SimpleValue: TOK_NULL  */
#line 1666 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 3651 "asn1p_y.c"
    break;

  case 164: /* SimpleValue: TOK_FALSE  */
#line 1671 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 3661 "asn1p_y.c"
    break;

  case 165: /* SimpleValue: TOK_TRUE  */
#line 1676 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 3671 "asn1p_y.c"
    break;

  case 171: /* DefinedValue: TypeRefName '.' Identifier  */
#line 1689 "asn1p_y.y"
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
#line 3690 "asn1p_y.c"
    break;

  case 172: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 1707 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
	}
#line 3699 "asn1p_y.c"
    break;

  case 173: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 1711 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 3709 "asn1p_y.c"
    break;

  case 174: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 1716 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 3719 "asn1p_y.c"
    break;

  case 175: /* Opaque: OpaqueFirstToken  */
#line 1724 "asn1p_y.y"
                     {
		(yyval.tv_opaque).len = (yyvsp[0].tv_opaque).len + 1;
		(yyval.tv_opaque).buf = malloc(1 + (yyval.tv_opaque).len + 1);
		checkmem((yyval.tv_opaque).buf);
		(yyval.tv_opaque).buf[0] = '{';
		memcpy((yyval.tv_opaque).buf + 1, (yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len);
		(yyval.tv_opaque).buf[(yyval.tv_opaque).len] = '\0';
		free((yyvsp[0].tv_opaque).buf);
    }
#line 3733 "asn1p_y.c"
    break;

  case 176: /* Opaque: Opaque TOK_opaque  */
#line 1733 "asn1p_y.y"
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
#line 3750 "asn1p_y.c"
    break;

  case 178: /* OpaqueFirstToken: Identifier  */
#line 1749 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 3759 "asn1p_y.c"
    break;

  case 179: /* BasicTypeId: TOK_BOOLEAN  */
#line 1755 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 3765 "asn1p_y.c"
    break;

  case 180: /* BasicTypeId: TOK_NULL  */
#line 1756 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_NULL; }
#line 3771 "asn1p_y.c"
    break;

  case 181: /* BasicTypeId: TOK_REAL  */
#line 1757 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 3777 "asn1p_y.c"
    break;

  case 182: /* BasicTypeId: TOK_OCTET TOK_STRING  */
#line 1758 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 3783 "asn1p_y.c"
    break;

  case 183: /* BasicTypeId: TOK_OBJECT TOK_IDENTIFIER  */
#line 1759 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 3789 "asn1p_y.c"
    break;

  case 184: /* BasicTypeId: TOK_RELATIVE_OID  */
#line 1760 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 3795 "asn1p_y.c"
    break;

  case 185: /* BasicTypeId: TOK_EXTERNAL  */
#line 1761 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 3801 "asn1p_y.c"
    break;

  case 186: /* BasicTypeId: TOK_EMBEDDED TOK_PDV  */
#line 1762 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 3807 "asn1p_y.c"
    break;

  case 187: /* BasicTypeId: TOK_CHARACTER TOK_STRING  */
#line 1763 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 3813 "asn1p_y.c"
    break;

  case 188: /* BasicTypeId: TOK_UTCTime  */
#line 1764 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 3819 "asn1p_y.c"
    break;

  case 189: /* BasicTypeId: TOK_GeneralizedTime  */
#line 1765 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 3825 "asn1p_y.c"
    break;

  case 192: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 1774 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 3831 "asn1p_y.c"
    break;

  case 193: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 1775 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 3837 "asn1p_y.c"
    break;

  case 194: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 1776 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 3843 "asn1p_y.c"
    break;

  case 195: /* BuiltinType: BasicTypeId  */
#line 1780 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3854 "asn1p_y.c"
    break;

  case 196: /* BuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 1786 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 3864 "asn1p_y.c"
    break;

  case 197: /* BuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 1791 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 3874 "asn1p_y.c"
    break;

  case 198: /* BuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 1796 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 3884 "asn1p_y.c"
    break;

  case 199: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 1801 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 3894 "asn1p_y.c"
    break;

  case 200: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 1806 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 3905 "asn1p_y.c"
    break;

  case 201: /* BasicString: TOK_BMPString  */
#line 1815 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 3911 "asn1p_y.c"
    break;

  case 202: /* BasicString: TOK_GeneralString  */
#line 1816 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 3920 "asn1p_y.c"
    break;

  case 203: /* BasicString: TOK_GraphicString  */
#line 1820 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 3929 "asn1p_y.c"
    break;

  case 204: /* BasicString: TOK_IA5String  */
#line 1824 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 3935 "asn1p_y.c"
    break;

  case 205: /* BasicString: TOK_ISO646String  */
#line 1825 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 3941 "asn1p_y.c"
    break;

  case 206: /* BasicString: TOK_NumericString  */
#line 1826 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 3947 "asn1p_y.c"
    break;

  case 207: /* BasicString: TOK_PrintableString  */
#line 1827 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 3953 "asn1p_y.c"
    break;

  case 208: /* BasicString: TOK_T61String  */
#line 1828 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 3962 "asn1p_y.c"
    break;

  case 209: /* BasicString: TOK_TeletexString  */
#line 1832 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 3968 "asn1p_y.c"
    break;

  case 210: /* BasicString: TOK_UniversalString  */
#line 1833 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 3974 "asn1p_y.c"
    break;

  case 211: /* BasicString: TOK_UTF8String  */
#line 1834 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 3980 "asn1p_y.c"
    break;

  case 212: /* BasicString: TOK_VideotexString  */
#line 1835 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 3989 "asn1p_y.c"
    break;

  case 213: /* BasicString: TOK_VisibleString  */
#line 1839 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 3995 "asn1p_y.c"
    break;

  case 214: /* BasicString: TOK_ObjectDescriptor  */
#line 1840 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 4001 "asn1p_y.c"
    break;

  case 219: /* optConstraint: %empty  */
#line 1852 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4007 "asn1p_y.c"
    break;

  case 221: /* optManyConstraints: %empty  */
#line 1857 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4013 "asn1p_y.c"
    break;

  case 223: /* optSizeOrConstraint: %empty  */
#line 1862 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4019 "asn1p_y.c"
    break;

  case 226: /* Constraint: '(' ConstraintSpec ')'  */
#line 1868 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 4027 "asn1p_y.c"
    break;

  case 228: /* ManyConstraints: ManyConstraints Constraint  */
#line 1875 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 4039 "asn1p_y.c"
    break;

  case 232: /* ElementSetSpecs: "..."  */
#line 1889 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 4048 "asn1p_y.c"
    break;

  case 234: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 1894 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 4059 "asn1p_y.c"
    break;

  case 235: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 1900 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 4072 "asn1p_y.c"
    break;

  case 237: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 1912 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 4080 "asn1p_y.c"
    break;

  case 239: /* Unions: Unions UnionMark Intersections  */
#line 1919 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4088 "asn1p_y.c"
    break;

  case 241: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 1926 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4096 "asn1p_y.c"
    break;

  case 243: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 1934 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4104 "asn1p_y.c"
    break;

  case 245: /* Elements: '(' ElementSetSpec ')'  */
#line 1941 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 4117 "asn1p_y.c"
    break;

  case 246: /* SubtypeElements: SingleValue  */
#line 1952 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 4128 "asn1p_y.c"
    break;

  case 247: /* SubtypeElements: ContainedSubtype  */
#line 1958 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 4139 "asn1p_y.c"
    break;

  case 253: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 1974 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 4147 "asn1p_y.c"
    break;

  case 254: /* SizeConstraint: TOK_SIZE Constraint  */
#line 1979 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 4155 "asn1p_y.c"
    break;

  case 255: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 1984 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 4165 "asn1p_y.c"
    break;

  case 256: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 1989 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 4179 "asn1p_y.c"
    break;

  case 257: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2001 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 4191 "asn1p_y.c"
    break;

  case 259: /* LowerEndValue: TOK_MIN  */
#line 2011 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 4200 "asn1p_y.c"
    break;

  case 261: /* UpperEndValue: TOK_MAX  */
#line 2018 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 4209 "asn1p_y.c"
    break;

  case 263: /* BitStringValue: TOK_bstring  */
#line 2026 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 4219 "asn1p_y.c"
    break;

  case 264: /* BitStringValue: TOK_hstring  */
#line 2031 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 4229 "asn1p_y.c"
    break;

  case 265: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 2039 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 4239 "asn1p_y.c"
    break;

  case 266: /* ContainedSubtype: DefinedUntaggedType  */
#line 2045 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 4249 "asn1p_y.c"
    break;

  case 267: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 2057 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 4257 "asn1p_y.c"
    break;

  case 268: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 2060 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4267 "asn1p_y.c"
    break;

  case 272: /* FullSpecification: '{' TypeConstraints '}'  */
#line 2068 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 4273 "asn1p_y.c"
    break;

  case 273: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 2070 "asn1p_y.y"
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
#line 4290 "asn1p_y.c"
    break;

  case 274: /* TypeConstraints: NamedConstraint  */
#line 2083 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 4300 "asn1p_y.c"
    break;

  case 275: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 2088 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 4309 "asn1p_y.c"
    break;

  case 276: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 2094 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 4322 "asn1p_y.c"
    break;

  case 277: /* optPresenceConstraint: %empty  */
#line 2108 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 4328 "asn1p_y.c"
    break;

  case 278: /* optPresenceConstraint: PresenceConstraint  */
#line 2109 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 4334 "asn1p_y.c"
    break;

  case 279: /* PresenceConstraint: TOK_PRESENT  */
#line 2113 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 4342 "asn1p_y.c"
    break;

  case 280: /* PresenceConstraint: TOK_ABSENT  */
#line 2116 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 4350 "asn1p_y.c"
    break;

  case 281: /* PresenceConstraint: TOK_OPTIONAL  */
#line 2119 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 4358 "asn1p_y.c"
    break;

  case 285: /* $@5: %empty  */
#line 2134 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 4364 "asn1p_y.c"
    break;

  case 286: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@5 Opaque  */
#line 2134 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 4377 "asn1p_y.c"
    break;

  case 287: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 2145 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
	}
#line 4388 "asn1p_y.c"
    break;

  case 288: /* ConstraintRangeSpec: ".."  */
#line 2154 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 4394 "asn1p_y.c"
    break;

  case 289: /* ConstraintRangeSpec: ".." '<'  */
#line 2155 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 4400 "asn1p_y.c"
    break;

  case 290: /* ConstraintRangeSpec: '<' ".."  */
#line 2156 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 4406 "asn1p_y.c"
    break;

  case 291: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 2157 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 4412 "asn1p_y.c"
    break;

  case 292: /* TableConstraint: SimpleTableConstraint  */
#line 2160 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4420 "asn1p_y.c"
    break;

  case 293: /* TableConstraint: ComponentRelationConstraint  */
#line 2163 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4428 "asn1p_y.c"
    break;

  case 294: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 2172 "asn1p_y.y"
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
#line 4446 "asn1p_y.c"
    break;

  case 295: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 2188 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 4454 "asn1p_y.c"
    break;

  case 296: /* AtNotationList: AtNotationElement  */
#line 2194 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 4465 "asn1p_y.c"
    break;

  case 297: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 2200 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 4478 "asn1p_y.c"
    break;

  case 298: /* AtNotationElement: '@' ComponentIdList  */
#line 2214 "asn1p_y.y"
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
#line 4494 "asn1p_y.c"
    break;

  case 299: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 2225 "asn1p_y.y"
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
#line 4511 "asn1p_y.c"
    break;

  case 300: /* ComponentIdList: Identifier  */
#line 2241 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 4519 "asn1p_y.c"
    break;

  case 301: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 2244 "asn1p_y.y"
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
#line 4535 "asn1p_y.c"
    break;

  case 302: /* optMarker: %empty  */
#line 2264 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 4544 "asn1p_y.c"
    break;

  case 303: /* optMarker: Marker  */
#line 2268 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 4550 "asn1p_y.c"
    break;

  case 304: /* Marker: TOK_OPTIONAL  */
#line 2272 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 4559 "asn1p_y.c"
    break;

  case 305: /* Marker: TOK_DEFAULT Value  */
#line 2276 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 4568 "asn1p_y.c"
    break;

  case 306: /* IdentifierList: IdentifierElement  */
#line 2283 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 4578 "asn1p_y.c"
    break;

  case 307: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 2288 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 4587 "asn1p_y.c"
    break;

  case 308: /* IdentifierElement: Identifier  */
#line 2294 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 4599 "asn1p_y.c"
    break;

  case 309: /* NamedNumberList: NamedNumber  */
#line 2303 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4609 "asn1p_y.c"
    break;

  case 310: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 2308 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4618 "asn1p_y.c"
    break;

  case 311: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 2315 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4631 "asn1p_y.c"
    break;

  case 312: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 2323 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4644 "asn1p_y.c"
    break;

  case 313: /* NamedBitList: NamedBit  */
#line 2333 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4654 "asn1p_y.c"
    break;

  case 314: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 2338 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4663 "asn1p_y.c"
    break;

  case 315: /* NamedBit: Identifier '(' "number" ')'  */
#line 2345 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 4676 "asn1p_y.c"
    break;

  case 316: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 2353 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4689 "asn1p_y.c"
    break;

  case 317: /* Enumerations: UniverationList  */
#line 2363 "asn1p_y.y"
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
#line 4707 "asn1p_y.c"
    break;

  case 318: /* UniverationList: UniverationElement  */
#line 2378 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4717 "asn1p_y.c"
    break;

  case 319: /* UniverationList: UniverationList ',' UniverationElement  */
#line 2383 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4726 "asn1p_y.c"
    break;

  case 320: /* UniverationElement: Identifier  */
#line 2390 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 4738 "asn1p_y.c"
    break;

  case 321: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 2397 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4751 "asn1p_y.c"
    break;

  case 322: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 2405 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4764 "asn1p_y.c"
    break;

  case 323: /* UniverationElement: SignedNumber  */
#line 2413 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 4776 "asn1p_y.c"
    break;

  case 324: /* UniverationElement: "..."  */
#line 2420 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 4789 "asn1p_y.c"
    break;

  case 325: /* SignedNumber: "number"  */
#line 2431 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 4798 "asn1p_y.c"
    break;

  case 326: /* SignedNumber: "negative number"  */
#line 2435 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 4807 "asn1p_y.c"
    break;

  case 327: /* RealValue: TOK_realnumber  */
#line 2442 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 4816 "asn1p_y.c"
    break;

  case 328: /* optTag: %empty  */
#line 2473 "asn1p_y.y"
        { memset(&(yyval.a_tag), 0, sizeof((yyval.a_tag))); }
#line 4822 "asn1p_y.c"
    break;

  case 329: /* optTag: Tag  */
#line 2474 "asn1p_y.y"
              { (yyval.a_tag) = (yyvsp[0].a_tag); }
#line 4828 "asn1p_y.c"
    break;

  case 330: /* Tag: TagTypeValue TagPlicit  */
#line 2478 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 4837 "asn1p_y.c"
    break;

  case 331: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 2485 "asn1p_y.y"
                                    {
		(yyval.a_tag) = (yyvsp[-2].a_tag);
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 4846 "asn1p_y.c"
    break;

  case 332: /* TagClass: %empty  */
#line 2491 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 4852 "asn1p_y.c"
    break;

  case 333: /* TagClass: TOK_UNIVERSAL  */
#line 2492 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 4858 "asn1p_y.c"
    break;

  case 334: /* TagClass: TOK_APPLICATION  */
#line 2493 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 4864 "asn1p_y.c"
    break;

  case 335: /* TagClass: TOK_PRIVATE  */
#line 2494 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 4870 "asn1p_y.c"
    break;

  case 336: /* TagPlicit: %empty  */
#line 2498 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 4876 "asn1p_y.c"
    break;

  case 337: /* TagPlicit: TOK_IMPLICIT  */
#line 2499 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 4882 "asn1p_y.c"
    break;

  case 338: /* TagPlicit: TOK_EXPLICIT  */
#line 2500 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 4888 "asn1p_y.c"
    break;

  case 339: /* TypeRefName: TOK_typereference  */
#line 2504 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 4897 "asn1p_y.c"
    break;

  case 340: /* TypeRefName: TOK_capitalreference  */
#line 2508 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 4906 "asn1p_y.c"
    break;

  case 341: /* optIdentifier: %empty  */
#line 2516 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 4912 "asn1p_y.c"
    break;

  case 342: /* optIdentifier: Identifier  */
#line 2517 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 4920 "asn1p_y.c"
    break;

  case 343: /* Identifier: "identifier"  */
#line 2523 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 4929 "asn1p_y.c"
    break;

  case 344: /* IdentifierAsReference: Identifier  */
#line 2530 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 4939 "asn1p_y.c"
    break;

  case 345: /* IdentifierAsValue: IdentifierAsReference  */
#line 2537 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 4947 "asn1p_y.c"
    break;


#line 4951 "asn1p_y.c"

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

#line 2541 "asn1p_y.y"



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
			case ' ': case '\r': case '\n':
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
			case ' ': case '\r': case '\n':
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

