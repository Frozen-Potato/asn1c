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
  YYSYMBOL_optImports = 142,               /* optImports  */
  YYSYMBOL_ImportsDefinition = 143,        /* ImportsDefinition  */
  YYSYMBOL_optImportsBundleSet = 144,      /* optImportsBundleSet  */
  YYSYMBOL_ImportsBundleSet = 145,         /* ImportsBundleSet  */
  YYSYMBOL_AssignedIdentifier = 146,       /* AssignedIdentifier  */
  YYSYMBOL_ImportsBundle = 147,            /* ImportsBundle  */
  YYSYMBOL_ImportsList = 148,              /* ImportsList  */
  YYSYMBOL_ImportsElement = 149,           /* ImportsElement  */
  YYSYMBOL_optExports = 150,               /* optExports  */
  YYSYMBOL_ExportsDefinition = 151,        /* ExportsDefinition  */
  YYSYMBOL_ExportsBody = 152,              /* ExportsBody  */
  YYSYMBOL_ExportsElement = 153,           /* ExportsElement  */
  YYSYMBOL_ValueSet = 154,                 /* ValueSet  */
  YYSYMBOL_ValueSetTypeAssignment = 155,   /* ValueSetTypeAssignment  */
  YYSYMBOL_DefinedType = 156,              /* DefinedType  */
  YYSYMBOL_DataTypeReference = 157,        /* DataTypeReference  */
  YYSYMBOL_ParameterArgumentList = 158,    /* ParameterArgumentList  */
  YYSYMBOL_ParameterArgumentName = 159,    /* ParameterArgumentName  */
  YYSYMBOL_ActualParameterList = 160,      /* ActualParameterList  */
  YYSYMBOL_ActualParameter = 161,          /* ActualParameter  */
  YYSYMBOL_162_2 = 162,                    /* $@2  */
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
#define YYLAST   1034

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  126
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  147
/* YYNRULES -- Number of rules.  */
#define YYNRULES  355
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  555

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
     560,   569,   572,   575,   578,   582,   605,   606,   615,   628,
     631,   648,   655,   669,   676,   688,   701,   702,   705,   715,
     721,   722,   725,   730,   737,   738,   749,   760,   765,   772,
     778,   784,   794,   795,   807,   810,   813,   821,   826,   833,
     839,   845,   854,   857,   864,   893,   903,   911,   937,   970,
     976,   992,   998,  1006,  1017,  1030,  1035,  1040,  1045,  1051,
    1060,  1065,  1072,  1073,  1081,  1089,  1103,  1103,  1131,  1132,
    1135,  1140,  1144,  1154,  1161,  1167,  1174,  1180,  1185,  1192,
    1197,  1200,  1207,  1217,  1218,  1222,  1229,  1239,  1248,  1258,
    1270,  1285,  1310,  1333,  1343,  1354,  1364,  1375,  1397,  1409,
    1410,  1417,  1416,  1425,  1429,  1436,  1440,  1443,  1447,  1453,
    1461,  1470,  1481,  1484,  1491,  1513,  1535,  1558,  1565,  1584,
    1585,  1588,  1589,  1595,  1601,  1607,  1617,  1627,  1633,  1645,
    1660,  1668,  1676,  1687,  1698,  1720,  1728,  1737,  1741,  1746,
    1755,  1760,  1765,  1773,  1796,  1806,  1807,  1808,  1816,  1816,
    1824,  1829,  1834,  1839,  1840,  1841,  1842,  1846,  1853,  1867,
    1885,  1889,  1894,  1902,  1911,  1926,  1927,  1933,  1934,  1935,
    1936,  1937,  1938,  1939,  1940,  1941,  1942,  1943,  1944,  1945,
    1952,  1953,  1954,  1958,  1964,  1969,  1974,  1979,  1984,  1993,
    1994,  1998,  2002,  2003,  2004,  2005,  2006,  2010,  2011,  2012,
    2013,  2017,  2018,  2025,  2025,  2026,  2026,  2030,  2031,  2035,
    2036,  2040,  2041,  2042,  2048,  2054,  2055,  2064,  2064,  2066,
    2069,  2073,  2074,  2080,  2091,  2092,  2098,  2099,  2105,  2106,
    2113,  2114,  2120,  2121,  2132,  2138,  2144,  2145,  2147,  2148,
    2149,  2154,  2159,  2164,  2169,  2181,  2190,  2191,  2197,  2198,
    2203,  2206,  2211,  2219,  2225,  2237,  2240,  2246,  2247,  2247,
    2248,  2250,  2263,  2268,  2274,  2288,  2289,  2293,  2296,  2299,
    2307,  2308,  2309,  2314,  2313,  2325,  2333,  2339,  2351,  2352,
    2353,  2354,  2357,  2360,  2369,  2385,  2391,  2397,  2411,  2422,
    2438,  2441,  2461,  2465,  2469,  2473,  2480,  2485,  2491,  2500,
    2505,  2512,  2520,  2530,  2535,  2542,  2550,  2560,  2575,  2580,
    2587,  2594,  2602,  2610,  2617,  2628,  2632,  2639,  2670,  2671,
    2675,  2682,  2688,  2689,  2690,  2691,  2695,  2696,  2697,  2701,
    2705,  2713,  2714,  2720,  2727,  2734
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

#define YYPACT_NINF (-335)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-351)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
      76,  -335,  -335,   233,   147,   233,  -335,  -335,   233,  -335,
    -335,   -63,    48,    92,  -335,  -335,  -335,  -335,    53,  -335,
      45,   205,  -335,  -335,   169,   128,   138,   167,   237,   213,
     307,   205,  -335,   216,  -335,  -335,  -335,  -335,  -335,   314,
    -335,  -335,   246,    70,   304,  -335,   310,  -335,   274,  -335,
     164,  -335,   264,  -335,  -335,    90,   855,  -335,  -335,  -335,
     208,   281,  -335,   280,   208,  -335,    50,  -335,   288,  -335,
    -335,   384,  -335,  -335,  -335,  -335,  -335,  -335,  -335,  -335,
    -335,  -335,  -335,  -335,  -335,   855,  -335,  -335,  -335,  -335,
    -335,    13,   283,  -335,  -335,  -335,  -335,   233,   208,   291,
    -335,  -335,    38,   796,   125,   401,  -335,   932,  -335,    60,
     405,   -63,  -335,  -335,   296,  -335,  -335,   134,   166,   297,
     369,   322,  -335,   324,   301,   336,   305,  -335,  -335,   341,
     306,  -335,   361,   332,  -335,  -335,   124,   132,  -335,  -335,
     118,  -335,   311,   308,  -335,    87,  -335,  -335,  -335,  -335,
     932,  -335,  -335,  -335,  -335,   413,   313,   309,   312,  -335,
    -335,  -335,  -335,   616,  -335,  -335,   299,   233,   338,    21,
     396,   320,  -335,    29,  -335,    65,   358,   423,  -335,  -335,
     308,    68,   353,   360,  -335,  -335,    68,   362,    19,   796,
     208,  -335,  -335,   308,  -335,  -335,   710,   318,   323,   464,
    -335,  -335,  -335,  -335,  -335,  -335,  -335,  -335,  -335,   316,
     317,  -335,  -335,  -335,  -335,  -335,  -335,  -335,  -335,  -335,
    -335,  -335,   326,  -335,  -335,   186,    28,   165,  -335,  -335,
    -335,  -335,   325,  -335,  -335,  -335,  -335,   173,  -335,  -335,
     423,   423,   321,   176,  -335,  -335,  -335,  -335,   283,  -335,
     335,   328,  -335,  -335,   339,  -335,   185,  -335,   340,  -335,
     374,   337,   343,  -335,  -335,    64,   283,   330,   334,   354,
     425,   283,   427,   308,   283,  -335,   206,   342,  -335,   233,
     494,   308,  -335,  -335,   346,  -335,  -335,   345,   273,   277,
    -335,   364,  -335,  -335,  -335,  -335,  -335,     1,     5,  -335,
    -335,  -335,  -335,  -335,  -335,   352,  -335,   423,   356,   423,
      38,   468,  -335,  -335,  -335,  -335,   370,  -335,   211,  -335,
    -335,  -335,  -335,   365,   208,  -335,   372,   423,   423,   231,
     616,   308,  -335,   283,  -335,    64,   -11,    64,    -5,   387,
     -11,    64,   385,   299,   366,  -335,   423,  -335,   212,  -335,
     375,   249,  -335,    29,   932,   308,  -335,  -335,    65,   249,
    -335,   423,   249,   283,  -335,    25,   616,  -335,  -335,  -335,
      64,   208,   303,   602,   378,   442,   616,  -335,  -335,  -335,
    -335,   308,   380,   381,   382,  -335,  -335,   383,  -335,  -335,
     602,  -335,  -335,   602,   602,   373,   386,   260,   376,   283,
    -335,  -335,   283,  -335,  -335,   313,   231,  -335,   710,   616,
    -335,  -335,  -335,  -335,  -335,  -335,   492,  -335,  -335,  -335,
      44,  -335,  -335,   368,  -335,  -335,    64,     4,  -335,    64,
    -335,  -335,   430,  -335,  -335,  -335,  -335,  -335,  -335,   423,
     290,  -335,  -335,  -335,  -335,  -335,  -335,  -335,   397,   399,
    -335,   406,   407,  -335,    78,  -335,  -335,  -335,  -335,  -335,
     491,  -335,  -335,  -335,    31,  -335,  -335,  -335,  -335,  -335,
     408,   277,  -335,  -335,  -335,   404,  -335,  -335,  -335,    14,
     219,  -335,  -335,  -335,  -335,   492,  -335,  -335,  -335,  -335,
    -335,  -335,  -335,    64,  -335,   412,  -335,   414,   415,  -335,
    -335,  -335,  -335,    10,   231,   616,   411,   224,  -335,   308,
     494,  -335,   423,   409,  -335,  -335,   376,  -335,  -335,  -335,
    -335,  -335,  -335,  -335,   492,  -335,   423,  -335,   423,   163,
    -335,  -335,   409,   423,  -335,    51,   226,  -335,  -335,  -335,
    -335,  -335,  -335,  -335,  -335,  -335,    51,    63,  -335,  -335,
    -335,    35,  -335,  -335,  -335
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   349,   350,     0,     0,     3,     4,     6,     2,     1,
       5,     8,     0,     0,     9,   353,    16,    11,     0,    12,
      14,    17,    10,    13,     0,     0,     0,     0,     0,     0,
       0,    18,    19,     0,    25,    23,    21,    24,    22,     0,
      20,    15,    52,     0,     0,    27,    36,    53,     0,    56,
       0,    57,    59,    61,     7,    40,     0,    37,    55,    54,
       0,     0,    39,     0,    41,    42,     0,    47,    49,    51,
     209,     0,   210,   211,   212,   213,   214,   222,   215,   216,
     217,   218,   219,   220,   221,    28,    29,    33,    31,    32,
      35,   338,   338,    58,    60,    38,    43,     0,     0,     0,
      34,    30,   338,     0,   342,     0,   132,     0,   339,   346,
       0,    44,    48,    50,     0,    70,    69,   150,   151,     0,
     147,     0,   187,     0,     0,     0,   201,   193,   197,     0,
     200,   188,     0,     0,   189,   192,   231,   231,   196,   140,
       0,    73,     0,   229,   139,    65,   203,   199,   141,   198,
       0,    75,   344,   345,   343,     0,     0,   150,   151,   133,
     348,   347,   340,     0,    45,    46,     0,     0,     0,     0,
       0,   202,   195,   338,   194,     0,     0,     0,   191,   190,
       0,   338,     0,     0,   232,   233,   338,     0,   338,     0,
       0,   135,   235,   230,    67,    68,     0,     0,     0,     0,
      63,   271,   180,   272,   335,   336,   337,   181,   182,     0,
       0,   171,   170,   172,   168,   164,   165,   166,   175,   176,
     173,   174,   354,   355,   177,   338,   338,     0,   105,   152,
     158,   159,   154,   155,   157,   153,   208,     0,   316,   318,
       0,     0,   129,     0,    97,   100,   101,   137,   338,   334,
       0,   327,   328,   333,   330,   149,     0,   319,     0,   262,
       0,     0,    89,    90,    96,   312,   338,   150,   151,     0,
       0,   338,     0,     0,   338,   267,     0,     0,   240,   168,
       0,   229,   274,   270,     0,   237,   239,   241,   244,   246,
     248,   250,   252,   256,   257,   259,   260,     0,   254,   255,
     258,   238,   290,   292,   291,   302,   303,   351,     0,   351,
     338,     0,    74,    77,    76,   236,   170,    86,     0,    80,
      82,    83,    84,   354,     0,   341,     0,     0,     0,     0,
       0,   163,   160,   338,   108,   312,   312,   312,   163,   103,
     312,   312,   119,     0,     0,   207,     0,   148,     0,   323,
       0,     0,   142,   338,     0,   229,    99,   205,     0,     0,
     204,     0,     0,   338,   143,   338,     0,   314,    94,   313,
     312,     0,     0,     0,     0,   295,     0,   261,   273,   263,
     264,     0,     0,     0,     0,   134,   234,     0,   223,   224,
       0,   225,   226,     0,     0,   298,     0,     0,     0,   338,
     352,   144,   338,    72,    71,     0,     0,    66,     0,     0,
      79,    78,    62,   178,   179,   185,   169,   183,   186,   167,
     312,   109,   116,     0,   115,   118,   312,   103,   104,   312,
     113,   114,     0,   102,   120,   106,   156,   317,   206,     0,
       0,   130,   131,   354,    98,   138,   136,   329,     0,     0,
     320,     0,     0,    95,   338,    91,   315,    93,   245,   293,
       0,   296,   277,   275,     0,   276,   278,   279,   304,   253,
     242,   247,   249,   251,   299,   300,   269,   265,   268,     0,
       0,   306,   137,   137,    64,    87,    81,    85,   184,   117,
     161,   162,   111,   312,   110,     0,   324,     0,     0,   332,
     331,   322,   321,     0,     0,     0,     0,     0,   282,   227,
       0,   301,     0,   308,   310,   305,     0,   145,   146,   112,
     121,   325,   326,    92,   294,   297,     0,   280,     0,   285,
     228,   243,   309,     0,   307,     0,     0,   283,   288,   289,
     287,   284,   286,   311,   125,   126,     0,     0,   123,   127,
     281,     0,   122,   124,   128
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -335,  -335,   531,   319,  -335,  -335,   426,  -335,   518,  -335,
    -335,   507,  -335,  -335,  -335,   454,  -335,  -335,  -335,  -335,
    -335,   476,  -335,   443,  -335,  -335,  -335,   483,   139,  -335,
     -99,  -335,  -335,   357,  -335,   137,  -335,   363,    96,   188,
    -335,   198,   244,   129,  -335,   217,  -335,  -335,  -335,     9,
    -199,  -150,   -75,  -335,  -335,   -97,  -152,  -335,   -93,   207,
    -335,   388,  -335,   215,  -154,   344,   347,  -335,  -160,  -335,
    -184,  -187,  -335,  -331,  -335,  -335,  -335,  -335,    61,  -335,
    -335,  -335,  -189,   429,  -135,  -124,  -335,  -335,   377,  -269,
    -335,   172,   175,  -251,  -335,  -335,   263,  -335,  -335,  -335,
    -335,   174,  -335,  -335,  -335,  -335,  -335,  -335,  -335,    43,
      46,  -335,  -335,  -335,  -335,  -335,  -335,  -335,  -335,  -335,
    -335,  -335,    62,    69,  -302,  -335,  -335,   234,  -335,   222,
    -335,   145,  -335,  -335,   227,  -149,  -335,  -168,   -66,  -335,
    -335,  -335,   -36,   278,   -12,  -335,  -334
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    13,    14,    18,    19,    30,
      31,    32,    44,    45,    85,    86,    56,    57,    63,    64,
     165,    65,    66,    67,    46,    47,    50,    51,   200,    87,
     281,    88,   140,   141,   318,   319,   406,   261,   262,   263,
     243,   244,   115,   429,   227,   228,   433,   434,   535,   547,
     548,   264,   105,   106,   282,   142,   265,   354,   355,   143,
     144,   145,   232,   233,   549,   336,   337,    89,   283,   329,
     216,   217,   218,   416,   417,   146,   147,   148,   149,   390,
     393,   529,   191,   183,   192,   193,   284,   285,   286,   287,
     288,   289,   290,   291,   292,   293,   294,   295,   296,   297,
     477,   298,   219,   299,   300,   463,   465,   466,   467,   507,
     508,   541,   542,   301,   302,   504,   303,   397,   304,   305,
     306,   480,   481,   513,   368,   369,   237,   238,   256,   257,
     348,   349,   250,   251,   252,   220,   221,   107,   108,   109,
     155,   162,     7,   399,   222,   223,   224
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   184,   184,   215,   139,   247,    20,    52,   139,   322,
     159,   384,   321,   247,   234,   523,   102,   110,   247,    68,
      91,   246,   310,   245,    52,    15,   253,   116,    68,   454,
     366,    53,    15,   422,   424,   425,    15,   150,   430,   431,
      15,   544,    15,    69,    92,   259,   338,   332,    53,    91,
      12,   139,    69,   197,   230,   231,   545,   544,   315,    15,
      16,   111,    68,   260,    15,    16,   367,   151,   457,   544,
     230,   231,   545,    92,   114,   485,    15,   204,   205,    15,
     247,    15,   230,   231,   545,   366,    69,     1,     2,    15,
     139,   426,   385,     1,     2,    48,   356,   139,   247,   320,
     428,    15,   194,   195,    97,   366,   260,     1,     2,   160,
     182,   395,   423,   311,   370,  -266,   260,    90,   489,   182,
     161,   367,   458,   150,   492,   396,   103,   494,   365,  -266,
     509,   229,   235,   104,    21,   236,   242,   512,   377,   104,
     242,   367,   506,   473,    62,   104,    90,     9,   104,   104,
     335,   339,   152,   151,   313,   546,   554,   239,   104,   182,
      24,   248,    17,   254,   441,   258,   446,    22,    98,   266,
     419,   546,   448,   524,   266,   451,   249,   552,   314,   242,
       3,    33,   -88,   546,   323,   247,   538,    49,   104,   242,
     234,   519,   509,    34,   509,   247,   375,   247,   104,   378,
     196,   246,   442,   245,   331,   332,   456,   420,   153,   253,
     449,   453,   180,   452,   427,   379,   461,    15,   234,    15,
     180,   322,   154,    25,   321,     1,     2,   333,   347,   350,
      35,   482,   188,    26,   483,   404,   189,   181,   415,   182,
     539,   531,    15,   383,   540,   186,   462,   182,  -349,   487,
       1,     2,  -349,   498,    27,   139,    28,   167,   421,    36,
      15,   204,   205,   334,   380,    29,   209,   210,   201,   202,
     203,    15,   204,   205,   206,   207,   208,   209,   210,   342,
    -350,    59,    60,   343,  -350,   315,   247,   345,   410,   168,
     352,   346,   315,   -26,   353,   400,    43,   400,    37,   360,
    -107,    15,   497,   361,  -107,    38,   104,   209,   210,   139,
      39,   320,   411,   211,    15,   413,   414,   418,   225,   226,
       1,     2,   230,   231,    10,   407,   438,    10,   476,   408,
     439,   212,    41,   515,   239,   229,   235,   516,   527,   443,
     550,   248,   528,    42,   528,   525,   254,   443,   553,   258,
     443,    54,   553,   266,   213,     1,     2,   230,   231,   413,
     414,   201,   202,   203,    15,   204,   205,   206,   207,   208,
     267,   268,    55,   214,   530,   157,   158,    61,   269,   381,
     382,   388,   389,   391,   392,   230,   231,   490,   491,   517,
     518,    58,   270,   271,   418,    94,   323,    95,   272,   185,
     185,    99,   100,   104,   156,   113,   211,   273,   163,   166,
     169,   171,   170,   172,   173,   174,   274,   176,   175,   177,
     178,   179,   275,   182,   212,   198,   199,   350,   443,   240,
     190,   276,   167,   241,    15,   168,   307,   324,   309,   327,
     328,   180,   266,   351,   325,   330,   358,   213,   344,   357,
     363,   364,   443,   371,   359,   362,   277,   372,   374,   373,
     376,   365,   386,   387,   278,   398,   279,   514,   280,   394,
     401,   405,   201,   202,   203,    15,   204,   205,   206,   207,
     208,   267,   268,   428,   409,  -188,   412,   460,   432,   269,
     440,   459,   418,   464,   470,   468,   475,   474,   469,   488,
     514,   479,   201,   202,   203,    15,   204,   205,   206,   207,
     208,   267,   268,   499,   443,   500,   443,   211,   273,   269,
     495,   543,   501,   502,   505,   520,   510,   274,   511,   526,
     521,   522,   533,   275,     8,   212,    23,   164,    40,   101,
      96,   112,   276,    93,   484,   486,   312,   211,   273,   308,
     503,   444,   180,   455,   403,   551,   493,   274,   213,   436,
     435,   445,   471,   275,   255,   212,   187,   277,   472,   536,
     340,   478,   276,   341,   537,   278,   326,   214,   534,   280,
     437,   532,   180,   450,   496,   447,     0,   402,   213,     0,
       0,     0,     0,     0,     0,     0,     0,   277,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   214,     0,   280,
     201,   202,   203,    15,   204,   205,   206,   207,   208,   267,
     268,     0,     0,     0,   201,   202,   203,    15,   204,   205,
     206,   207,   208,   209,   210,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   211,   273,     0,     0,     0,
       0,     0,     0,     0,     0,   274,     0,     0,     0,   211,
       0,   275,     0,   212,     0,     0,     0,     0,     0,     0,
     276,     0,     0,     0,     0,     0,     0,   212,     0,     0,
     180,     0,     0,     0,     0,     0,   213,     0,     0,     0,
       0,     0,     0,     0,     0,   277,     0,     0,     0,     0,
     213,     0,     0,     0,     0,   214,     0,   280,   201,   202,
     203,    15,   204,   205,   206,   207,   208,   267,   268,   214,
       0,     0,   119,     0,     0,     0,   120,     0,     0,     0,
     121,    70,   122,     0,   123,   124,     0,     0,     0,     0,
       0,     0,     0,     0,   125,     0,     0,     0,   126,     0,
       0,     0,   127,   211,     0,   128,    72,    73,    74,     0,
       0,     0,     0,     0,   129,     0,   130,    75,     0,     0,
       0,   316,    76,   132,    77,   133,     0,     0,     0,     0,
       0,     0,    78,     0,   134,   135,   136,   137,     0,     0,
       0,    79,     0,    80,   213,     0,     0,     0,    81,   138,
      82,    83,    84,   117,   118,     0,     0,     0,   119,     0,
       0,     0,   120,   317,     0,     0,   121,    70,   122,     0,
     123,   124,     0,     0,     0,     0,     0,     0,     0,     0,
     125,     0,     0,     0,   126,     0,     0,     0,   127,     0,
       0,   128,    72,    73,    74,     0,     0,     0,     0,     0,
     129,     0,   130,    75,     0,     0,    15,   131,    76,   132,
      77,   133,     1,     2,     0,     0,     0,     0,    78,     0,
     134,   135,   136,   137,     0,     0,    70,    79,     0,    80,
       0,     0,     0,     0,    81,   138,    82,    83,    84,     0,
       0,    71,     0,     0,     0,     0,     0,     0,     0,     0,
       0,    72,    73,    74,     0,     0,   104,     0,     0,     0,
       0,     0,    75,     0,     0,     0,     0,    76,     0,    77,
       0,     0,     0,     0,     0,     0,     0,    78,     0,     0,
       0,     0,     0,     0,     0,     0,    79,     0,    80,   157,
     158,     0,     0,    81,   119,    82,    83,    84,   120,     0,
       0,     0,   121,    70,   122,     0,   123,   124,     0,     0,
       0,     0,     0,     0,     0,     0,   125,     0,     0,     0,
     126,     0,     0,     0,   127,     0,     0,   128,    72,    73,
      74,     0,     0,     0,     0,     0,   129,     0,   130,    75,
       0,     0,     0,   131,    76,   132,    77,   133,     0,     0,
       0,     0,     0,     0,    78,     0,   134,   135,   136,   137,
       0,     0,     0,    79,     0,    80,     0,     0,     0,     0,
      81,   138,    82,    83,    84
};

static const yytype_int16 yycheck[] =
{
      12,   136,   137,   163,   103,   173,    18,    43,   107,   196,
     107,   280,   196,   181,   168,     5,     3,    92,   186,    55,
      56,   173,     3,   173,    60,    11,   175,   102,    64,     4,
      41,    43,    11,   335,   336,   337,    11,   103,   340,   341,
      11,     6,    11,    55,    56,   180,    18,    19,    60,    85,
     113,   150,    64,   150,    19,    20,    21,     6,   193,    11,
      12,    97,    98,    38,    11,    12,    77,   103,   370,     6,
      19,    20,    21,    85,    36,   406,    11,    12,    13,    11,
     248,    11,    19,    20,    21,    41,    98,    17,    18,    11,
     189,    96,   281,    17,    18,    25,   248,   196,   266,   196,
      96,    11,    15,    16,    54,    41,    38,    17,    18,    49,
     115,   110,   123,   188,   266,   110,    38,    56,   420,   115,
      60,    77,   373,   189,   426,   124,   113,   429,   118,   124,
     464,   167,   168,   120,    42,   114,   111,   123,   273,   120,
     111,    77,   111,   394,    54,   120,    85,     0,   120,   120,
     225,   226,    27,   189,   190,   120,   121,   169,   120,   115,
     115,   173,   114,   175,   351,   177,   355,   114,   118,   181,
     330,   120,   359,   504,   186,   362,   111,   114,   190,   111,
     104,    12,   114,   120,   196,   353,    23,   117,   120,   111,
     344,   493,   526,    65,   528,   363,   271,   365,   120,   274,
     113,   353,   351,   353,    18,    19,   366,   331,    83,   358,
     359,   363,    88,   362,   338,     9,   376,    11,   372,    11,
      88,   408,    97,    18,   408,    17,    18,    41,   240,   241,
      92,   399,   114,    28,   402,   310,   118,   113,     7,   115,
      77,   510,    11,   279,    81,   113,   381,   115,   114,   409,
      17,    18,   118,   440,    49,   354,    51,   123,   333,    92,
      11,    12,    13,    77,   276,    60,    17,    18,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,   114,
     114,   117,   118,   118,   118,   420,   454,   114,   324,   123,
     114,   118,   427,    47,   118,   307,    50,   309,    61,   114,
     114,    11,    12,   118,   118,    92,   120,    17,    18,   408,
       3,   408,   324,    53,    11,   327,   328,   329,    19,    20,
      17,    18,    19,    20,     5,   114,   114,     8,    68,   118,
     118,    71,   116,   114,   346,   371,   372,   118,   114,   351,
     114,   353,   118,    29,   118,   505,   358,   359,   547,   361,
     362,    47,   551,   365,    94,    17,    18,    19,    20,   371,
     372,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    62,   113,   509,    17,    18,   113,    25,    37,
      38,   108,   109,   106,   107,    19,    20,    19,    20,   482,
     483,   117,    39,    40,   406,   114,   408,   117,    45,   136,
     137,   113,    18,   120,     3,   114,    53,    54,     3,   113,
     113,    89,    43,    89,   113,    79,    63,    76,   113,   113,
      59,    89,    69,   115,    71,    12,   113,   439,   440,    33,
     119,    78,   123,   113,    11,   123,    76,   119,    76,   123,
     123,    88,   454,   122,   121,   119,   118,    94,   123,   114,
      76,   114,   464,   123,   115,   115,   103,   123,    33,   105,
      33,   118,   116,   118,   111,   113,   113,   479,   115,   105,
     114,     3,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    96,   119,   115,   114,    45,   103,    25,
     115,   113,   504,   113,   111,   114,   110,   124,   116,     7,
     512,   125,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,   116,   526,   116,   528,    53,    54,    25,
      90,   533,   116,   116,    33,   113,   118,    63,   124,   118,
     116,   116,   123,    69,     3,    71,    18,   111,    31,    85,
      64,    98,    78,    60,   405,   408,   189,    53,    54,   186,
     454,   353,    88,   365,   310,   546,   427,    63,    94,   344,
     343,   354,   390,    69,   176,    71,   137,   103,   393,   526,
     226,   397,    78,   226,   528,   111,   199,   113,   516,   115,
     346,   512,    88,   361,   439,   358,    -1,   309,    94,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   103,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   113,    -1,   115,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    -1,    -1,    -1,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    53,    54,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    63,    -1,    -1,    -1,    53,
      -1,    69,    -1,    71,    -1,    -1,    -1,    -1,    -1,    -1,
      78,    -1,    -1,    -1,    -1,    -1,    -1,    71,    -1,    -1,
      88,    -1,    -1,    -1,    -1,    -1,    94,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   103,    -1,    -1,    -1,    -1,
      94,    -1,    -1,    -1,    -1,   113,    -1,   115,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,   113,
      -1,    -1,    22,    -1,    -1,    -1,    26,    -1,    -1,    -1,
      30,    31,    32,    -1,    34,    35,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    44,    -1,    -1,    -1,    48,    -1,
      -1,    -1,    52,    53,    -1,    55,    56,    57,    58,    -1,
      -1,    -1,    -1,    -1,    64,    -1,    66,    67,    -1,    -1,
      -1,    71,    72,    73,    74,    75,    -1,    -1,    -1,    -1,
      -1,    -1,    82,    -1,    84,    85,    86,    87,    -1,    -1,
      -1,    91,    -1,    93,    94,    -1,    -1,    -1,    98,    99,
     100,   101,   102,    17,    18,    -1,    -1,    -1,    22,    -1,
      -1,    -1,    26,   113,    -1,    -1,    30,    31,    32,    -1,
      34,    35,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      44,    -1,    -1,    -1,    48,    -1,    -1,    -1,    52,    -1,
      -1,    55,    56,    57,    58,    -1,    -1,    -1,    -1,    -1,
      64,    -1,    66,    67,    -1,    -1,    11,    71,    72,    73,
      74,    75,    17,    18,    -1,    -1,    -1,    -1,    82,    -1,
      84,    85,    86,    87,    -1,    -1,    31,    91,    -1,    93,
      -1,    -1,    -1,    -1,    98,    99,   100,   101,   102,    -1,
      -1,    46,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    56,    57,    58,    -1,    -1,   120,    -1,    -1,    -1,
      -1,    -1,    67,    -1,    -1,    -1,    -1,    72,    -1,    74,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    82,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    91,    -1,    93,    17,
      18,    -1,    -1,    98,    22,   100,   101,   102,    26,    -1,
      -1,    -1,    30,    31,    32,    -1,    34,    35,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    44,    -1,    -1,    -1,
      48,    -1,    -1,    -1,    52,    -1,    -1,    55,    56,    57,
      58,    -1,    -1,    -1,    -1,    -1,    64,    -1,    66,    67,
      -1,    -1,    -1,    71,    72,    73,    74,    75,    -1,    -1,
      -1,    -1,    -1,    -1,    82,    -1,    84,    85,    86,    87,
      -1,    -1,    -1,    91,    -1,    93,    -1,    -1,    -1,    -1,
      98,    99,   100,   101,   102
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    17,    18,   104,   127,   128,   129,   268,   128,     0,
     129,   130,   113,   131,   132,    11,    12,   114,   133,   134,
     270,    42,   114,   134,   115,    18,    28,    49,    51,    60,
     135,   136,   137,    12,    65,    92,    92,    61,    92,     3,
     137,   116,    29,    50,   138,   139,   150,   151,    25,   117,
     152,   153,   268,   270,    47,    62,   142,   143,   117,   117,
     118,   113,    54,   144,   145,   147,   148,   149,   268,   270,
      31,    46,    56,    57,    58,    67,    72,    74,    82,    91,
      93,    98,   100,   101,   102,   140,   141,   155,   157,   193,
     204,   268,   270,   153,   114,   117,   147,    54,   118,   113,
      18,   141,     3,   113,   120,   178,   179,   263,   264,   265,
     178,   268,   149,   114,    36,   168,   178,    17,    18,    22,
      26,    30,    32,    34,    35,    44,    48,    52,    55,    64,
      66,    71,    73,    75,    84,    85,    86,    87,    99,   156,
     158,   159,   181,   185,   186,   187,   201,   202,   203,   204,
     264,   268,    27,    83,    97,   266,     3,    17,    18,   181,
      49,    60,   267,     3,   132,   146,   113,   123,   123,   113,
      43,    89,    89,   113,    79,   113,    76,   113,    59,    89,
      88,   113,   115,   209,   210,   222,   113,   209,   114,   118,
     119,   208,   210,   211,    15,    16,   113,   181,    12,   113,
     154,     8,     9,    10,    12,    13,    14,    15,    16,    17,
      18,    53,    71,    94,   113,   194,   196,   197,   198,   228,
     261,   262,   270,   271,   272,    19,    20,   170,   171,   268,
      19,    20,   188,   189,   190,   268,   114,   252,   253,   270,
      33,   113,   111,   166,   167,   177,   182,   263,   270,   111,
     258,   259,   260,   261,   270,   187,   254,   255,   270,   210,
      38,   163,   164,   165,   177,   182,   270,    17,    18,    25,
      39,    40,    45,    54,    63,    69,    78,   103,   111,   113,
     115,   156,   180,   194,   212,   213,   214,   215,   216,   217,
     218,   219,   220,   221,   222,   223,   224,   225,   227,   229,
     230,   239,   240,   242,   244,   245,   246,    76,   163,    76,
       3,   178,   159,   268,   270,   210,    71,   113,   160,   161,
     181,   196,   197,   270,   119,   121,   214,   123,   123,   195,
     119,    18,    19,    41,    77,   178,   191,   192,    18,   178,
     191,   192,   114,   118,   123,   114,   118,   270,   256,   257,
     270,   122,   114,   118,   183,   184,   182,   114,   118,   115,
     114,   118,   115,    76,   114,   118,    41,    77,   250,   251,
     182,   123,   123,   105,    33,   178,    33,   210,   178,     9,
     270,    37,    38,   268,   215,   208,   116,   118,   108,   109,
     205,   106,   107,   206,   105,   110,   124,   243,   113,   269,
     270,   114,   269,   168,   178,     3,   162,   114,   118,   119,
     268,   270,   114,   270,   270,     7,   199,   200,   270,   194,
     211,   178,   250,   123,   250,   250,    96,   211,    96,   169,
     250,   250,   103,   172,   173,   171,   189,   253,   114,   118,
     115,   197,   261,   270,   167,   185,   208,   260,   197,   261,
     255,   197,   261,   182,     4,   165,   194,   250,   219,   113,
      45,   194,   210,   231,   113,   232,   233,   234,   114,   116,
     111,   217,   218,   219,   124,   110,    68,   226,   227,   125,
     247,   248,   263,   263,   154,   199,   161,   194,     7,   250,
      19,    20,   250,   169,   250,    90,   257,    12,   197,   116,
     116,   116,   116,   164,   241,    33,   111,   235,   236,   272,
     118,   124,   123,   249,   270,   114,   118,   184,   184,   250,
     113,   116,   116,     5,   199,   194,   118,   114,   118,   207,
     210,   215,   249,   123,   248,   174,   235,   236,    23,    77,
      81,   237,   238,   270,     6,    21,   120,   175,   176,   190,
     114,   175,   114,   176,   121
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   126,   127,   127,   128,   128,   130,   129,   131,   131,
     132,   132,   133,   133,   134,   134,   134,   135,   135,   136,
     136,   137,   137,   137,   137,   137,   138,   138,   139,   140,
     140,   141,   141,   141,   141,   141,   142,   142,   143,   143,
     144,   144,   145,   145,   146,   146,   147,   148,   148,   149,
     149,   149,   150,   150,   151,   151,   151,   152,   152,   153,
     153,   153,   154,   155,   155,   156,   156,   156,   156,   157,
     157,   157,   157,   158,   158,   159,   159,   159,   159,   159,
     160,   160,   161,   161,   161,   161,   162,   161,   163,   163,
     164,   164,   164,   165,   165,   165,   165,   166,   166,   167,
     167,   167,   168,   169,   169,   170,   170,   171,   171,   171,
     171,   171,   171,   171,   171,   171,   171,   171,   171,   172,
     172,   174,   173,   175,   175,   176,   176,   176,   176,   177,
     177,   177,   178,   179,   180,   181,   182,   183,   184,   185,
     185,   186,   186,   186,   186,   186,   186,   186,   186,   186,
     187,   187,   187,   187,   187,   188,   188,   189,   190,   190,
     191,   191,   191,   192,   193,   194,   194,   194,   195,   194,
     196,   196,   196,   196,   196,   196,   196,   197,   197,   197,
     198,   198,   198,   199,   199,   200,   200,   201,   201,   201,
     201,   201,   201,   201,   201,   201,   201,   201,   201,   201,
     202,   202,   202,   203,   203,   203,   203,   203,   203,   204,
     204,   204,   204,   204,   204,   204,   204,   204,   204,   204,
     204,   204,   204,   205,   205,   206,   206,   207,   207,   208,
     208,   209,   209,   209,   210,   211,   211,   212,   212,   213,
     214,   214,   214,   214,   215,   215,   216,   216,   217,   217,
     218,   218,   219,   219,   220,   220,   220,   220,   220,   220,
     220,   221,   222,   223,   223,   224,   225,   225,   226,   226,
     227,   228,   228,   229,   229,   230,   230,   231,   232,   232,
     233,   234,   235,   235,   236,   237,   237,   238,   238,   238,
     239,   239,   239,   241,   240,   242,   242,   242,   243,   243,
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
       2,     1,     1,     1,     2,     1,     0,     1,     3,     2,
       0,     1,     1,     2,     0,     1,     4,     1,     3,     1,
       3,     1,     0,     1,     3,     3,     2,     1,     3,     1,
       3,     1,     3,     4,     7,     1,     4,     2,     2,     3,
       3,     6,     6,     1,     3,     1,     3,     3,     4,     4,
       1,     3,     1,     1,     1,     3,     0,     3,     0,     1,
       1,     3,     5,     3,     2,     3,     1,     1,     3,     2,
       1,     1,     5,     0,     1,     1,     3,     1,     2,     3,
       4,     4,     5,     3,     3,     3,     3,     4,     3,     0,
       1,     0,     6,     1,     2,     1,     1,     1,     3,     1,
       3,     3,     1,     2,     2,     2,     3,     0,     2,     1,
       1,     1,     4,     4,     4,     6,     6,     1,     4,     3,
       1,     1,     3,     3,     3,     1,     3,     1,     1,     1,
       1,     3,     3,     1,     4,     1,     1,     3,     0,     3,
       1,     1,     1,     1,     1,     1,     1,     1,     3,     3,
       1,     1,     1,     1,     2,     1,     1,     1,     1,     1,
       2,     2,     1,     1,     2,     2,     1,     1,     1,     1,
       1,     1,     2,     1,     4,     4,     5,     4,     3,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     0,     1,     0,
       1,     0,     1,     1,     3,     1,     2,     1,     1,     1,
       1,     1,     3,     5,     1,     3,     1,     3,     1,     3,
       1,     3,     1,     3,     1,     1,     1,     1,     1,     1,
       1,     2,     2,     2,     2,     3,     1,     1,     1,     1,
       1,     1,     1,     2,     1,     3,     3,     1,     1,     1,
       3,     5,     1,     3,     3,     0,     1,     1,     1,     1,
       1,     1,     1,     0,     5,     2,     3,     5,     1,     2,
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
#line 2044 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 443 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2052 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 449 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2062 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 454 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2071 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 471 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2077 "asn1p_y.c"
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
#line 2099 "asn1p_y.c"
    break;

  case 8: /* optObjectIdentifier: %empty  */
#line 500 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2105 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: ObjectIdentifier  */
#line 501 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2111 "asn1p_y.c"
    break;

  case 10: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 505 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2119 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' '}'  */
#line 508 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2127 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 514 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2138 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 520 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2149 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierElement: Identifier  */
#line 529 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2158 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 533 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2167 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: "number"  */
#line 537 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2176 "asn1p_y.c"
    break;

  case 17: /* optModuleDefinitionFlags: %empty  */
#line 547 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2182 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 548 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2190 "asn1p_y.c"
    break;

  case 19: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 557 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2198 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 560 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2206 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 569 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2214 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 572 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2222 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 575 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2230 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 578 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2238 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 582 "asn1p_y.y"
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
#line 2260 "asn1p_y.c"
    break;

  case 26: /* optModuleBody: %empty  */
#line 605 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2266 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: ModuleBody  */
#line 606 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2274 "asn1p_y.c"
    break;

  case 28: /* ModuleBody: optExports optImports AssignmentList  */
#line 615 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2289 "asn1p_y.c"
    break;

  case 29: /* AssignmentList: Assignment  */
#line 628 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2297 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: AssignmentList Assignment  */
#line 631 "asn1p_y.y"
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
#line 2312 "asn1p_y.c"
    break;

  case 31: /* Assignment: DataTypeReference  */
#line 648 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2324 "asn1p_y.c"
    break;

  case 32: /* Assignment: ValueAssignment  */
#line 655 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2336 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueSetTypeAssignment  */
#line 669 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2348 "asn1p_y.c"
    break;

  case 34: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference  */
#line 676 "asn1p_y.y"
                                                    {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[0].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[0].tv_str));
		(yyval.a_module) = 0;
	}
#line 2361 "asn1p_y.c"
    break;

  case 35: /* Assignment: BasicString  */
#line 688 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2371 "asn1p_y.c"
    break;

  case 36: /* optImports: %empty  */
#line 701 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2377 "asn1p_y.c"
    break;

  case 38: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 705 "asn1p_y.y"
                                            {
		if(!saved_aid && 0)
			return asn1p_report("Unterminated IMPORTS FROM, "
					"expected semicolon ';'");
		saved_aid = 0;
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2389 "asn1p_y.c"
    break;

  case 39: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 715 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2397 "asn1p_y.c"
    break;

  case 40: /* optImportsBundleSet: %empty  */
#line 721 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2403 "asn1p_y.c"
    break;

  case 42: /* ImportsBundleSet: ImportsBundle  */
#line 725 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2413 "asn1p_y.c"
    break;

  case 43: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 730 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2422 "asn1p_y.c"
    break;

  case 44: /* AssignedIdentifier: %empty  */
#line 737 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2428 "asn1p_y.c"
    break;

  case 45: /* AssignedIdentifier: ObjectIdentifier  */
#line 738 "asn1p_y.y"
                           {
		if((yyvsp[0].a_oid) && (yyvsp[0].a_oid)->arcs_count == 0) {
			asn1p_oid_free((yyvsp[0].a_oid));
			(yyval.a_aid).oid = 0;
		} else {
			(yyval.a_aid).oid = (yyvsp[0].a_oid);
		}
	}
#line 2441 "asn1p_y.c"
    break;

  case 46: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier  */
#line 749 "asn1p_y.y"
                                                            {
		(yyval.a_xports) = (yyvsp[-3].a_xports);
		(yyval.a_xports)->fromModuleName = (yyvsp[-1].tv_str);
		(yyval.a_xports)->identifier = (yyvsp[0].a_aid);
		/* This stupid thing is used for look-back hack. */
		saved_aid = (yyval.a_xports)->identifier.oid ? 0 : &((yyval.a_xports)->identifier);
		checkmem((yyval.a_xports));
	}
#line 2454 "asn1p_y.c"
    break;

  case 47: /* ImportsList: ImportsElement  */
#line 760 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2464 "asn1p_y.c"
    break;

  case 48: /* ImportsList: ImportsList ',' ImportsElement  */
#line 765 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2473 "asn1p_y.c"
    break;

  case 49: /* ImportsElement: TypeRefName  */
#line 772 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2484 "asn1p_y.c"
    break;

  case 50: /* ImportsElement: TypeRefName '{' '}'  */
#line 778 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2495 "asn1p_y.c"
    break;

  case 51: /* ImportsElement: Identifier  */
#line 784 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2506 "asn1p_y.c"
    break;

  case 52: /* optExports: %empty  */
#line 794 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2512 "asn1p_y.c"
    break;

  case 53: /* optExports: ExportsDefinition  */
#line 795 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 2526 "asn1p_y.c"
    break;

  case 54: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 807 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 2534 "asn1p_y.c"
    break;

  case 55: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 810 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 2542 "asn1p_y.c"
    break;

  case 56: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 813 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 2552 "asn1p_y.c"
    break;

  case 57: /* ExportsBody: ExportsElement  */
#line 821 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2562 "asn1p_y.c"
    break;

  case 58: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 826 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2571 "asn1p_y.c"
    break;

  case 59: /* ExportsElement: TypeRefName  */
#line 833 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2582 "asn1p_y.c"
    break;

  case 60: /* ExportsElement: TypeRefName '{' '}'  */
#line 839 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2593 "asn1p_y.c"
    break;

  case 61: /* ExportsElement: Identifier  */
#line 845 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2604 "asn1p_y.c"
    break;

  case 62: /* ValueSet: '{' ElementSetSpecs '}'  */
#line 854 "asn1p_y.y"
                                  { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 2610 "asn1p_y.c"
    break;

  case 63: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 857 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 2622 "asn1p_y.c"
    break;

  case 64: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 864 "asn1p_y.y"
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
#line 2643 "asn1p_y.c"
    break;

  case 65: /* DefinedType: ComplexTypeReference  */
#line 893 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2655 "asn1p_y.c"
    break;

  case 66: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 903 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2668 "asn1p_y.c"
    break;

  case 67: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 911 "asn1p_y.y"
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
#line 2699 "asn1p_y.c"
    break;

  case 68: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 937 "asn1p_y.y"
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
#line 2725 "asn1p_y.c"
    break;

  case 69: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 970 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
	}
#line 2736 "asn1p_y.c"
    break;

  case 70: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 976 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 2747 "asn1p_y.c"
    break;

  case 71: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 992 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
	}
#line 2757 "asn1p_y.c"
    break;

  case 72: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 998 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
	}
#line 2767 "asn1p_y.c"
    break;

  case 73: /* ParameterArgumentList: ParameterArgumentName  */
#line 1006 "asn1p_y.y"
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
#line 2783 "asn1p_y.c"
    break;

  case 74: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1017 "asn1p_y.y"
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
#line 2798 "asn1p_y.c"
    break;

  case 75: /* ParameterArgumentName: TypeRefName  */
#line 1030 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2808 "asn1p_y.c"
    break;

  case 76: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1035 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2818 "asn1p_y.c"
    break;

  case 77: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1040 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2828 "asn1p_y.c"
    break;

  case 78: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1045 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2839 "asn1p_y.c"
    break;

  case 79: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1051 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2850 "asn1p_y.c"
    break;

  case 80: /* ActualParameterList: ActualParameter  */
#line 1060 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2860 "asn1p_y.c"
    break;

  case 81: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1065 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2869 "asn1p_y.c"
    break;

  case 83: /* ActualParameter: SimpleValue  */
#line 1073 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 2882 "asn1p_y.c"
    break;

  case 84: /* ActualParameter: DefinedValue  */
#line 1081 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 2895 "asn1p_y.c"
    break;

  case 85: /* ActualParameter: Identifier ':' Value  */
#line 1089 "asn1p_y.y"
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
#line 2914 "asn1p_y.c"
    break;

  case 86: /* $@2: %empty  */
#line 1103 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 2920 "asn1p_y.c"
    break;

  case 87: /* ActualParameter: '{' $@2 Opaque  */
#line 1103 "asn1p_y.y"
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
#line 2936 "asn1p_y.c"
    break;

  case 88: /* optComponentTypeLists: %empty  */
#line 1131 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 2942 "asn1p_y.c"
    break;

  case 89: /* optComponentTypeLists: ComponentTypeLists  */
#line 1132 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 2948 "asn1p_y.c"
    break;

  case 90: /* ComponentTypeLists: ComponentType  */
#line 1135 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2958 "asn1p_y.c"
    break;

  case 91: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1140 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2967 "asn1p_y.c"
    break;

  case 92: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft ComponentTypeLists TOK_VBracketRight  */
#line 1144 "asn1p_y.y"
                                                                                       {
		(yyval.a_expr) = (yyvsp[-4].a_expr);
		(yyvsp[-1].a_expr)->meta_type = AMT_TYPE;
		(yyvsp[-1].a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyvsp[-1].a_expr)->marker.flags |= EM_OPTIONAL;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
	}
#line 2979 "asn1p_y.c"
    break;

  case 93: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1154 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 2991 "asn1p_y.c"
    break;

  case 94: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1161 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3002 "asn1p_y.c"
    break;

  case 95: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1167 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3014 "asn1p_y.c"
    break;

  case 96: /* ComponentType: ExtensionAndException  */
#line 1174 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3022 "asn1p_y.c"
    break;

  case 97: /* AlternativeTypeLists: AlternativeType  */
#line 1180 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3032 "asn1p_y.c"
    break;

  case 98: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1185 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3041 "asn1p_y.c"
    break;

  case 99: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1192 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
	}
#line 3051 "asn1p_y.c"
    break;

  case 100: /* AlternativeType: ExtensionAndException  */
#line 1197 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3059 "asn1p_y.c"
    break;

  case 101: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1200 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3068 "asn1p_y.c"
    break;

  case 102: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1207 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3080 "asn1p_y.c"
    break;

  case 103: /* optUNIQUE: %empty  */
#line 1217 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3086 "asn1p_y.c"
    break;

  case 104: /* optUNIQUE: TOK_UNIQUE  */
#line 1218 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3092 "asn1p_y.c"
    break;

  case 105: /* FieldSpec: ClassField  */
#line 1222 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3104 "asn1p_y.c"
    break;

  case 106: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1229 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3113 "asn1p_y.c"
    break;

  case 107: /* ClassField: TOK_typefieldreference  */
#line 1239 "asn1p_y.y"
                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_NOMARK;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3127 "asn1p_y.c"
    break;

  case 108: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1248 "asn1p_y.y"
                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3141 "asn1p_y.c"
    break;

  case 109: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1258 "asn1p_y.y"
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
#line 3156 "asn1p_y.c"
    break;

  case 110: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1270 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), (yyvsp[-2].a_expr));
	}
#line 3170 "asn1p_y.c"
    break;

  case 111: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1285 "asn1p_y.y"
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
#line 3195 "asn1p_y.c"
    break;

  case 112: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1310 "asn1p_y.y"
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
#line 3221 "asn1p_y.c"
    break;

  case 113: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1333 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3234 "asn1p_y.c"
    break;

  case 114: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1343 "asn1p_y.y"
                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3248 "asn1p_y.c"
    break;

  case 115: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1354 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3261 "asn1p_y.c"
    break;

  case 116: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1364 "asn1p_y.y"
                                                {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3275 "asn1p_y.c"
    break;

  case 117: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1375 "asn1p_y.y"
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
#line 3300 "asn1p_y.c"
    break;

  case 118: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1397 "asn1p_y.y"
                                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OSFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3314 "asn1p_y.c"
    break;

  case 119: /* optWithSyntax: %empty  */
#line 1409 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 3320 "asn1p_y.c"
    break;

  case 120: /* optWithSyntax: WithSyntax  */
#line 1410 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 3328 "asn1p_y.c"
    break;

  case 121: /* $@3: %empty  */
#line 1417 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 3334 "asn1p_y.c"
    break;

  case 122: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@3 WithSyntaxList '}'  */
#line 1419 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 3342 "asn1p_y.c"
    break;

  case 123: /* WithSyntaxList: WithSyntaxToken  */
#line 1425 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3351 "asn1p_y.c"
    break;

  case 124: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1429 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3360 "asn1p_y.c"
    break;

  case 125: /* WithSyntaxToken: TOK_whitespace  */
#line 1436 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 3369 "asn1p_y.c"
    break;

  case 126: /* WithSyntaxToken: TOK_Literal  */
#line 1440 "asn1p_y.y"
                      {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 3377 "asn1p_y.c"
    break;

  case 127: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1443 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 3386 "asn1p_y.c"
    break;

  case 128: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1447 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 3394 "asn1p_y.c"
    break;

  case 129: /* ExtensionAndException: "..."  */
#line 1453 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3407 "asn1p_y.c"
    break;

  case 130: /* ExtensionAndException: "..." '!' DefinedValue  */
#line 1461 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3421 "asn1p_y.c"
    break;

  case 131: /* ExtensionAndException: "..." '!' SignedNumber  */
#line 1470 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3435 "asn1p_y.c"
    break;

  case 133: /* TaggedType: optTag UntaggedType  */
#line 1484 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_tag);
    }
#line 3444 "asn1p_y.c"
    break;

  case 134: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1491 "asn1p_y.y"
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
#line 3468 "asn1p_y.c"
    break;

  case 135: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1513 "asn1p_y.y"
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
#line 3492 "asn1p_y.c"
    break;

  case 136: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1535 "asn1p_y.y"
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
#line 3517 "asn1p_y.c"
    break;

  case 137: /* NSTD_IndirectMarker: %empty  */
#line 1558 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 3526 "asn1p_y.c"
    break;

  case 138: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1565 "asn1p_y.y"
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
#line 3547 "asn1p_y.c"
    break;

  case 142: /* ConcreteTypeDeclaration: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1589 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3558 "asn1p_y.c"
    break;

  case 143: /* ConcreteTypeDeclaration: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 1595 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3569 "asn1p_y.c"
    break;

  case 144: /* ConcreteTypeDeclaration: TOK_SET '{' optComponentTypeLists '}'  */
#line 1601 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3580 "asn1p_y.c"
    break;

  case 145: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1607 "asn1p_y.y"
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
#line 3595 "asn1p_y.c"
    break;

  case 146: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1617 "asn1p_y.y"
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
#line 3610 "asn1p_y.c"
    break;

  case 147: /* ConcreteTypeDeclaration: TOK_ANY  */
#line 1627 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3621 "asn1p_y.c"
    break;

  case 148: /* ConcreteTypeDeclaration: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 1633 "asn1p_y.y"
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
#line 3638 "asn1p_y.c"
    break;

  case 149: /* ConcreteTypeDeclaration: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 1645 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3650 "asn1p_y.c"
    break;

  case 150: /* ComplexTypeReference: TOK_typereference  */
#line 1660 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 3663 "asn1p_y.c"
    break;

  case 151: /* ComplexTypeReference: TOK_capitalreference  */
#line 1668 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 3676 "asn1p_y.c"
    break;

  case 152: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 1676 "asn1p_y.y"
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
#line 3692 "asn1p_y.c"
    break;

  case 153: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 1687 "asn1p_y.y"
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
#line 3708 "asn1p_y.c"
    break;

  case 154: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1698 "asn1p_y.y"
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
#line 3732 "asn1p_y.c"
    break;

  case 155: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 1720 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 3745 "asn1p_y.c"
    break;

  case 156: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 1728 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 3757 "asn1p_y.c"
    break;

  case 158: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 1741 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 3766 "asn1p_y.c"
    break;

  case 159: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 1746 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 3775 "asn1p_y.c"
    break;

  case 160: /* FieldName: TOK_typefieldreference  */
#line 1755 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 3785 "asn1p_y.c"
    break;

  case 161: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 1760 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 3795 "asn1p_y.c"
    break;

  case 162: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 1765 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 3805 "asn1p_y.c"
    break;

  case 163: /* DefinedObjectClass: TOK_capitalreference  */
#line 1773 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 3815 "asn1p_y.c"
    break;

  case 164: /* ValueAssignment: Identifier Type TOK_PPEQ Value  */
#line 1796 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3827 "asn1p_y.c"
    break;

  case 167: /* Value: Identifier ':' Value  */
#line 1808 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 3840 "asn1p_y.c"
    break;

  case 168: /* $@4: %empty  */
#line 1816 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3846 "asn1p_y.c"
    break;

  case 169: /* Value: '{' $@4 Opaque  */
#line 1816 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
	}
#line 3856 "asn1p_y.c"
    break;

  case 170: /* SimpleValue: TOK_NULL  */
#line 1824 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 3866 "asn1p_y.c"
    break;

  case 171: /* SimpleValue: TOK_FALSE  */
#line 1829 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 3876 "asn1p_y.c"
    break;

  case 172: /* SimpleValue: TOK_TRUE  */
#line 1834 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 3886 "asn1p_y.c"
    break;

  case 178: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 1853 "asn1p_y.y"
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
#line 3905 "asn1p_y.c"
    break;

  case 179: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 1867 "asn1p_y.y"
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
#line 3924 "asn1p_y.c"
    break;

  case 180: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 1885 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
	}
#line 3933 "asn1p_y.c"
    break;

  case 181: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 1889 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 3943 "asn1p_y.c"
    break;

  case 182: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 1894 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 3953 "asn1p_y.c"
    break;

  case 183: /* Opaque: OpaqueFirstToken  */
#line 1902 "asn1p_y.y"
                     {
		(yyval.tv_opaque).len = (yyvsp[0].tv_opaque).len + 1;
		(yyval.tv_opaque).buf = malloc(1 + (yyval.tv_opaque).len + 1);
		checkmem((yyval.tv_opaque).buf);
		(yyval.tv_opaque).buf[0] = '{';
		memcpy((yyval.tv_opaque).buf + 1, (yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len);
		(yyval.tv_opaque).buf[(yyval.tv_opaque).len] = '\0';
		free((yyvsp[0].tv_opaque).buf);
    }
#line 3967 "asn1p_y.c"
    break;

  case 184: /* Opaque: Opaque TOK_opaque  */
#line 1911 "asn1p_y.y"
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
#line 3984 "asn1p_y.c"
    break;

  case 186: /* OpaqueFirstToken: Identifier  */
#line 1927 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 3993 "asn1p_y.c"
    break;

  case 187: /* BasicTypeId: TOK_BOOLEAN  */
#line 1933 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 3999 "asn1p_y.c"
    break;

  case 188: /* BasicTypeId: TOK_NULL  */
#line 1934 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_NULL; }
#line 4005 "asn1p_y.c"
    break;

  case 189: /* BasicTypeId: TOK_REAL  */
#line 1935 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 4011 "asn1p_y.c"
    break;

  case 190: /* BasicTypeId: TOK_OCTET TOK_STRING  */
#line 1936 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 4017 "asn1p_y.c"
    break;

  case 191: /* BasicTypeId: TOK_OBJECT TOK_IDENTIFIER  */
#line 1937 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 4023 "asn1p_y.c"
    break;

  case 192: /* BasicTypeId: TOK_RELATIVE_OID  */
#line 1938 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 4029 "asn1p_y.c"
    break;

  case 193: /* BasicTypeId: TOK_EXTERNAL  */
#line 1939 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 4035 "asn1p_y.c"
    break;

  case 194: /* BasicTypeId: TOK_EMBEDDED TOK_PDV  */
#line 1940 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 4041 "asn1p_y.c"
    break;

  case 195: /* BasicTypeId: TOK_CHARACTER TOK_STRING  */
#line 1941 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 4047 "asn1p_y.c"
    break;

  case 196: /* BasicTypeId: TOK_UTCTime  */
#line 1942 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 4053 "asn1p_y.c"
    break;

  case 197: /* BasicTypeId: TOK_GeneralizedTime  */
#line 1943 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 4059 "asn1p_y.c"
    break;

  case 200: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 1952 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 4065 "asn1p_y.c"
    break;

  case 201: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 1953 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 4071 "asn1p_y.c"
    break;

  case 202: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 1954 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 4077 "asn1p_y.c"
    break;

  case 203: /* BuiltinType: BasicTypeId  */
#line 1958 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4088 "asn1p_y.c"
    break;

  case 204: /* BuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 1964 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4098 "asn1p_y.c"
    break;

  case 205: /* BuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 1969 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4108 "asn1p_y.c"
    break;

  case 206: /* BuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 1974 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4118 "asn1p_y.c"
    break;

  case 207: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 1979 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4128 "asn1p_y.c"
    break;

  case 208: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 1984 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4139 "asn1p_y.c"
    break;

  case 209: /* BasicString: TOK_BMPString  */
#line 1993 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 4145 "asn1p_y.c"
    break;

  case 210: /* BasicString: TOK_GeneralString  */
#line 1994 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 4154 "asn1p_y.c"
    break;

  case 211: /* BasicString: TOK_GraphicString  */
#line 1998 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 4163 "asn1p_y.c"
    break;

  case 212: /* BasicString: TOK_IA5String  */
#line 2002 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 4169 "asn1p_y.c"
    break;

  case 213: /* BasicString: TOK_ISO646String  */
#line 2003 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 4175 "asn1p_y.c"
    break;

  case 214: /* BasicString: TOK_NumericString  */
#line 2004 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 4181 "asn1p_y.c"
    break;

  case 215: /* BasicString: TOK_PrintableString  */
#line 2005 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 4187 "asn1p_y.c"
    break;

  case 216: /* BasicString: TOK_T61String  */
#line 2006 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 4196 "asn1p_y.c"
    break;

  case 217: /* BasicString: TOK_TeletexString  */
#line 2010 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 4202 "asn1p_y.c"
    break;

  case 218: /* BasicString: TOK_UniversalString  */
#line 2011 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 4208 "asn1p_y.c"
    break;

  case 219: /* BasicString: TOK_UTF8String  */
#line 2012 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 4214 "asn1p_y.c"
    break;

  case 220: /* BasicString: TOK_VideotexString  */
#line 2013 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 4223 "asn1p_y.c"
    break;

  case 221: /* BasicString: TOK_VisibleString  */
#line 2017 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 4229 "asn1p_y.c"
    break;

  case 222: /* BasicString: TOK_ObjectDescriptor  */
#line 2018 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 4235 "asn1p_y.c"
    break;

  case 227: /* optConstraint: %empty  */
#line 2030 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4241 "asn1p_y.c"
    break;

  case 229: /* optManyConstraints: %empty  */
#line 2035 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4247 "asn1p_y.c"
    break;

  case 231: /* optSizeOrConstraint: %empty  */
#line 2040 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4253 "asn1p_y.c"
    break;

  case 233: /* optSizeOrConstraint: SizeConstraint  */
#line 2042 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 4261 "asn1p_y.c"
    break;

  case 234: /* Constraint: '(' ConstraintSpec ')'  */
#line 2048 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 4269 "asn1p_y.c"
    break;

  case 236: /* ManyConstraints: ManyConstraints Constraint  */
#line 2055 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 4281 "asn1p_y.c"
    break;

  case 240: /* ElementSetSpecs: "..."  */
#line 2069 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 4290 "asn1p_y.c"
    break;

  case 242: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2074 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 4301 "asn1p_y.c"
    break;

  case 243: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2080 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 4314 "asn1p_y.c"
    break;

  case 245: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2092 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 4322 "asn1p_y.c"
    break;

  case 247: /* Unions: Unions UnionMark Intersections  */
#line 2099 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4330 "asn1p_y.c"
    break;

  case 249: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2106 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4338 "asn1p_y.c"
    break;

  case 251: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2114 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4346 "asn1p_y.c"
    break;

  case 253: /* Elements: '(' ElementSetSpec ')'  */
#line 2121 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 4359 "asn1p_y.c"
    break;

  case 254: /* SubtypeElements: SingleValue  */
#line 2132 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 4370 "asn1p_y.c"
    break;

  case 255: /* SubtypeElements: ContainedSubtype  */
#line 2138 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 4381 "asn1p_y.c"
    break;

  case 261: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2154 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 4389 "asn1p_y.c"
    break;

  case 262: /* SizeConstraint: TOK_SIZE Constraint  */
#line 2159 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 4397 "asn1p_y.c"
    break;

  case 263: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 2164 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 4407 "asn1p_y.c"
    break;

  case 264: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 2169 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 4421 "asn1p_y.c"
    break;

  case 265: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2181 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 4433 "asn1p_y.c"
    break;

  case 267: /* LowerEndValue: TOK_MIN  */
#line 2191 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 4442 "asn1p_y.c"
    break;

  case 269: /* UpperEndValue: TOK_MAX  */
#line 2198 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 4451 "asn1p_y.c"
    break;

  case 271: /* BitStringValue: TOK_bstring  */
#line 2206 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 4461 "asn1p_y.c"
    break;

  case 272: /* BitStringValue: TOK_hstring  */
#line 2211 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 4471 "asn1p_y.c"
    break;

  case 273: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 2219 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 4481 "asn1p_y.c"
    break;

  case 274: /* ContainedSubtype: DefinedUntaggedType  */
#line 2225 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 4491 "asn1p_y.c"
    break;

  case 275: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 2237 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 4499 "asn1p_y.c"
    break;

  case 276: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 2240 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4509 "asn1p_y.c"
    break;

  case 280: /* FullSpecification: '{' TypeConstraints '}'  */
#line 2248 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 4515 "asn1p_y.c"
    break;

  case 281: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 2250 "asn1p_y.y"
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
#line 4532 "asn1p_y.c"
    break;

  case 282: /* TypeConstraints: NamedConstraint  */
#line 2263 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 4542 "asn1p_y.c"
    break;

  case 283: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 2268 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 4551 "asn1p_y.c"
    break;

  case 284: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 2274 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 4564 "asn1p_y.c"
    break;

  case 285: /* optPresenceConstraint: %empty  */
#line 2288 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 4570 "asn1p_y.c"
    break;

  case 286: /* optPresenceConstraint: PresenceConstraint  */
#line 2289 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 4576 "asn1p_y.c"
    break;

  case 287: /* PresenceConstraint: TOK_PRESENT  */
#line 2293 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 4584 "asn1p_y.c"
    break;

  case 288: /* PresenceConstraint: TOK_ABSENT  */
#line 2296 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 4592 "asn1p_y.c"
    break;

  case 289: /* PresenceConstraint: TOK_OPTIONAL  */
#line 2299 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 4600 "asn1p_y.c"
    break;

  case 293: /* $@5: %empty  */
#line 2314 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 4606 "asn1p_y.c"
    break;

  case 294: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@5 Opaque  */
#line 2314 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 4619 "asn1p_y.c"
    break;

  case 295: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 2325 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 4632 "asn1p_y.c"
    break;

  case 296: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 2333 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 4643 "asn1p_y.c"
    break;

  case 297: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 2339 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 4657 "asn1p_y.c"
    break;

  case 298: /* ConstraintRangeSpec: ".."  */
#line 2351 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 4663 "asn1p_y.c"
    break;

  case 299: /* ConstraintRangeSpec: ".." '<'  */
#line 2352 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 4669 "asn1p_y.c"
    break;

  case 300: /* ConstraintRangeSpec: '<' ".."  */
#line 2353 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 4675 "asn1p_y.c"
    break;

  case 301: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 2354 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 4681 "asn1p_y.c"
    break;

  case 302: /* TableConstraint: SimpleTableConstraint  */
#line 2357 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4689 "asn1p_y.c"
    break;

  case 303: /* TableConstraint: ComponentRelationConstraint  */
#line 2360 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4697 "asn1p_y.c"
    break;

  case 304: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 2369 "asn1p_y.y"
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
#line 4715 "asn1p_y.c"
    break;

  case 305: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 2385 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 4723 "asn1p_y.c"
    break;

  case 306: /* AtNotationList: AtNotationElement  */
#line 2391 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 4734 "asn1p_y.c"
    break;

  case 307: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 2397 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 4747 "asn1p_y.c"
    break;

  case 308: /* AtNotationElement: '@' ComponentIdList  */
#line 2411 "asn1p_y.y"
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
#line 4763 "asn1p_y.c"
    break;

  case 309: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 2422 "asn1p_y.y"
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
#line 4780 "asn1p_y.c"
    break;

  case 310: /* ComponentIdList: Identifier  */
#line 2438 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 4788 "asn1p_y.c"
    break;

  case 311: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 2441 "asn1p_y.y"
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
#line 4804 "asn1p_y.c"
    break;

  case 312: /* optMarker: %empty  */
#line 2461 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 4813 "asn1p_y.c"
    break;

  case 313: /* optMarker: Marker  */
#line 2465 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 4819 "asn1p_y.c"
    break;

  case 314: /* Marker: TOK_OPTIONAL  */
#line 2469 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 4828 "asn1p_y.c"
    break;

  case 315: /* Marker: TOK_DEFAULT Value  */
#line 2473 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 4837 "asn1p_y.c"
    break;

  case 316: /* IdentifierList: IdentifierElement  */
#line 2480 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 4847 "asn1p_y.c"
    break;

  case 317: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 2485 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 4856 "asn1p_y.c"
    break;

  case 318: /* IdentifierElement: Identifier  */
#line 2491 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 4868 "asn1p_y.c"
    break;

  case 319: /* NamedNumberList: NamedNumber  */
#line 2500 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4878 "asn1p_y.c"
    break;

  case 320: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 2505 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4887 "asn1p_y.c"
    break;

  case 321: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 2512 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4900 "asn1p_y.c"
    break;

  case 322: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 2520 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4913 "asn1p_y.c"
    break;

  case 323: /* NamedBitList: NamedBit  */
#line 2530 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4923 "asn1p_y.c"
    break;

  case 324: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 2535 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4932 "asn1p_y.c"
    break;

  case 325: /* NamedBit: Identifier '(' "number" ')'  */
#line 2542 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 4945 "asn1p_y.c"
    break;

  case 326: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 2550 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4958 "asn1p_y.c"
    break;

  case 327: /* Enumerations: UniverationList  */
#line 2560 "asn1p_y.y"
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
#line 4976 "asn1p_y.c"
    break;

  case 328: /* UniverationList: UniverationElement  */
#line 2575 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4986 "asn1p_y.c"
    break;

  case 329: /* UniverationList: UniverationList ',' UniverationElement  */
#line 2580 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4995 "asn1p_y.c"
    break;

  case 330: /* UniverationElement: Identifier  */
#line 2587 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 5007 "asn1p_y.c"
    break;

  case 331: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 2594 "asn1p_y.y"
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

  case 332: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 2602 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5033 "asn1p_y.c"
    break;

  case 333: /* UniverationElement: SignedNumber  */
#line 2610 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 5045 "asn1p_y.c"
    break;

  case 334: /* UniverationElement: "..."  */
#line 2617 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 5058 "asn1p_y.c"
    break;

  case 335: /* SignedNumber: "number"  */
#line 2628 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5067 "asn1p_y.c"
    break;

  case 336: /* SignedNumber: "negative number"  */
#line 2632 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5076 "asn1p_y.c"
    break;

  case 337: /* RealValue: TOK_realnumber  */
#line 2639 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 5085 "asn1p_y.c"
    break;

  case 338: /* optTag: %empty  */
#line 2670 "asn1p_y.y"
        { memset(&(yyval.a_tag), 0, sizeof((yyval.a_tag))); }
#line 5091 "asn1p_y.c"
    break;

  case 339: /* optTag: Tag  */
#line 2671 "asn1p_y.y"
              { (yyval.a_tag) = (yyvsp[0].a_tag); }
#line 5097 "asn1p_y.c"
    break;

  case 340: /* Tag: TagTypeValue TagPlicit  */
#line 2675 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 5106 "asn1p_y.c"
    break;

  case 341: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 2682 "asn1p_y.y"
                                    {
		(yyval.a_tag) = (yyvsp[-2].a_tag);
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 5115 "asn1p_y.c"
    break;

  case 342: /* TagClass: %empty  */
#line 2688 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 5121 "asn1p_y.c"
    break;

  case 343: /* TagClass: TOK_UNIVERSAL  */
#line 2689 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 5127 "asn1p_y.c"
    break;

  case 344: /* TagClass: TOK_APPLICATION  */
#line 2690 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 5133 "asn1p_y.c"
    break;

  case 345: /* TagClass: TOK_PRIVATE  */
#line 2691 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 5139 "asn1p_y.c"
    break;

  case 346: /* TagPlicit: %empty  */
#line 2695 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 5145 "asn1p_y.c"
    break;

  case 347: /* TagPlicit: TOK_IMPLICIT  */
#line 2696 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 5151 "asn1p_y.c"
    break;

  case 348: /* TagPlicit: TOK_EXPLICIT  */
#line 2697 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 5157 "asn1p_y.c"
    break;

  case 349: /* TypeRefName: TOK_typereference  */
#line 2701 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5166 "asn1p_y.c"
    break;

  case 350: /* TypeRefName: TOK_capitalreference  */
#line 2705 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5175 "asn1p_y.c"
    break;

  case 351: /* optIdentifier: %empty  */
#line 2713 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 5181 "asn1p_y.c"
    break;

  case 352: /* optIdentifier: Identifier  */
#line 2714 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5189 "asn1p_y.c"
    break;

  case 353: /* Identifier: "identifier"  */
#line 2720 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5198 "asn1p_y.c"
    break;

  case 354: /* IdentifierAsReference: Identifier  */
#line 2727 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 5208 "asn1p_y.c"
    break;

  case 355: /* IdentifierAsValue: IdentifierAsReference  */
#line 2734 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 5216 "asn1p_y.c"
    break;


#line 5220 "asn1p_y.c"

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

#line 2738 "asn1p_y.y"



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

